//TODO: parse CSV/OBJ files at compile time for #embed


#include "ffr.hpp"
#include <chrono>
#include <SDL3/SDL.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_events.h>
#include "mesh.hpp"
#include "renderer.hpp"
#include "level.hpp"
#include "game.hpp"


class VertexFunction
{
public:

    auto operator()(ffm::vec3& in) -> void
    {

        // // 1. Model Space -> World Space
        // ffm::fixed32 wx = in.x + modelPos.x;
        // ffm::fixed32 wy = in.y + modelPos.y;
        // ffm::fixed32 wz = in.z + modelPos.z;

        // // 2. World Space -> Camera-Relative Space (Translate FIRST)
        // // This makes the camera the origin (0,0,0) for the rotation
        // ffm::fixed32 dx = wx - camPos.x;
        // ffm::fixed32 dy = wy - camPos.y;
        // ffm::fixed32 dz = wz - camPos.z;

        // // 3. Apply Camera Yaw Rotation around the Camera's position
        // ffm::fixed32 rx = dx * camYawCos - dz * camYawSin;
        // ffm::fixed32 rz = dx * camYawSin + dz * camYawCos;
        // // dy remains unchanged (Yaw only affects X and Z)

        // // 4. Output to View Space
        // in.x = rx;
        // in.y = dy;
        // in.z = rz;


        in = in + modelPos - camPos;
    }

    ffm::vec3 camPos{0.0_fx, 0.0_fx, 0.0_fx};
    ffm::fixed32 camYawSin, camYawCos;
    ffm::fixed32 camPitchSin, camPitchCos;

    ffm::vec3 modelPos{0.0_fx, 0.0_fx, 0.0_fx};

    //for futrue use
    ffm::fixed32 modelYawSin, modelYawCos;
    ffm::fixed32 modelPitchSin, modelPitchCos;
};

class Context final : public ffr::BaseContext<Context,VertexFunction>
{
public:
    Context()
    {
        SDL_Init(SDL_INIT_VIDEO);
        SDL_CreateWindowAndRenderer("spaceroads-sdl",SCREEN_WIDTH*scale,SCREEN_HEIGHT*scale,0,&win,&ren);
        tex = SDL_CreateTexture(ren,SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, RENDER_WIDTH,RENDER_HEIGHT);
        SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_NEAREST);
        SDL_SetRenderTarget(ren,tex);
        setScreenSize(RENDER_WIDTH,RENDER_HEIGHT);
        setNearZ(1.0_fx);
        setAspectRatio(1.5_fx);
    }

    ~Context()
    {
        SDL_DestroyTexture(tex);
        SDL_DestroyRenderer(ren);
        SDL_DestroyWindow(win);
    }

    auto clear() -> void
    {
        SDL_SetRenderDrawColor(ren,0,0,0,255);
        SDL_RenderClear(ren);
    }

    auto present() -> void
    {

        SDL_SetRenderTarget(ren,nullptr);
        SDL_RenderTexture(ren,tex,nullptr,nullptr);
        SDL_RenderPresent(ren);
        SDL_SetRenderTarget(ren,tex);
    }

    auto lineHorizontal(int32_t x0, int32_t y0, int32_t x1, uint16_t color) -> void
    {
        auto cc = util::Convert555to888(color);
        SDL_SetRenderDrawColor(ren,cc[0],cc[1],cc[2],255);
        SDL_RenderLine(ren, x0,y0,x1,y0);
    }

    auto plot(int32_t x, int32_t y, uint16_t color) -> void
    {
        auto cc = util::Convert555to888(color);
        SDL_SetRenderDrawColor(ren,cc[0],cc[1],cc[2],255);
        SDL_RenderPoint(ren,x,y);
    }

private:
    int32_t scale = 4;
    int32_t SCREEN_WIDTH = 240;
    int32_t SCREEN_HEIGHT = 160;

    int32_t RENDER_WIDTH = 160;
    int32_t RENDER_HEIGHT = 128;

    SDL_Window* win{nullptr};
    SDL_Renderer* ren{nullptr};

    SDL_Texture* tex{nullptr};


};


class GameTimer {
public:
    using u32   = std::uint32_t;
    using clock = std::chrono::steady_clock;

    static constexpr u32 kMinHz      = 10;
    static constexpr u32 kMaxHz      = 60;
    static constexpr u32 kMaxCatchup = 5;

    explicit constexpr GameTimer(u32 hz) noexcept
        : hz_{std::clamp(hz, kMinHz, kMaxHz)},
        step_{std::chrono::duration_cast<clock::duration>(
                  std::chrono::duration<std::int64_t, std::ratio<1>>{1}) / hz_},
        dt_{ffm::fixed32::fromRaw(static_cast<std::int32_t>((65'536u + hz_ / 2) / hz_))} {}

    void start() noexcept { reset(); }

    // Call after pauses, menus, or loading to avoid a catch-up burst.
    void reset() noexcept {
        last_ = clock::now();
        acc_  = clock::duration::zero();
    }

    // Number of fixed logic steps due right now.
    [[nodiscard]] u32 poll() noexcept {
        const auto now     = clock::now();
        const auto elapsed = std::min<clock::duration>(now - last_, kMaxElapsed);
        last_ = now;

        acc_ += elapsed;

        u32 n = 0;
        while (acc_ >= step_ && n < kMaxCatchup) {
            acc_ -= step_;
            ++n;
        }
        if (n == kMaxCatchup) acc_ = clock::duration::zero();   // drop backlog
        return n;
    }

    // Calls f(dt) once per due step; dt is a constant fixed32 in seconds.
    template <std::invocable<ffm::fixed32> F>
    void run(F&& f) noexcept(noexcept(f(ffm::fixed32{}))) {
        for (u32 n = poll(); n != 0; --n) f(dt_);
    }

    [[nodiscard]] constexpr u32 hz() const noexcept { return hz_; }

    // Step length in seconds, Q16.16.
    [[nodiscard]] constexpr ffm::fixed32 dt() const noexcept { return dt_; }

    // Progress into the next step, [0, 1) in Q16.16 (render interpolation).
    [[nodiscard]] ffm::fixed32 alpha() const noexcept {
        const auto num = static_cast<std::uint64_t>(acc_.count()) << 16;
        const auto den = static_cast<std::uint64_t>(step_.count());
        return ffm::fixed32::fromRaw(static_cast<std::int32_t>(num / den));
    }

private:
    static constexpr clock::duration kMaxElapsed =
        std::chrono::duration_cast<clock::duration>(std::chrono::milliseconds{250});

    u32               hz_;
    clock::duration   step_;     // exact length of one logic step
    ffm::fixed32           dt_;
    clock::time_point last_{};
    clock::duration   acc_{};
};


auto main() -> int
{


    auto const * const lp = &level0;


    auto c1 = std::chrono::steady_clock::now();
    auto c2 = c1;

    GameTimer timer{30};
    timer.start();
    Game game;
    Renderer<Context> renderer;

    renderer.setPlayer(&game.player());
    renderer.setPlayerMesh(Mesh::SHIP_MESH);
    renderer.setLevel(&level0);
    renderer.setCamera(game.getCamera());



    bool running = true;
    while (running)
    {
        std::array<bool,10> inputs{};
        c2 = std::chrono::steady_clock::now();
        if(std::chrono::duration_cast<std::chrono::milliseconds>( c2.time_since_epoch()-c1.time_since_epoch()).count() >= 16)
        {
        SDL_Event e;
        while (SDL_PollEvent(&e))
        {
            if(e.type == SDL_EVENT_QUIT)
            {
                running = false;
            }
            else if(e.type == SDL_EVENT_MOUSE_MOTION)
            {

            }
        }
        if(bool doinput = true)
        {
        auto const * const keys = SDL_GetKeyboardState(nullptr);
        if (keys[SDL_SCANCODE_ESCAPE])
        {
            running = false;
        }
        if (keys[SDL_SCANCODE_X])
        {
            inputs[0] = true;
        }
        if (keys[SDL_SCANCODE_Z])
        {
            inputs[1] = true;
        }
        if (keys[SDL_SCANCODE_BACKSPACE])
        {
            inputs[2] = true;
        }
        if (keys[SDL_SCANCODE_RETURN])
        {
            inputs[3] = true;
        }
        if (keys[SDL_SCANCODE_RIGHT])
        {
            inputs[4] = true;
        }
        if (keys[SDL_SCANCODE_LEFT])
        {
            inputs[5] = true;
        }
        if (keys[SDL_SCANCODE_UP])
        {
            inputs[6] = true;
        }
        if (keys[SDL_SCANCODE_DOWN])
        {
            inputs[7] = true;
        }
        if (keys[SDL_SCANCODE_S])
        {
            inputs[8] = true;
        }
        if (keys[SDL_SCANCODE_A])
        {
            inputs[9] = true;
        }
        }


            game.processInputs(inputs);
            timer.run( [&](ffm::fixed32 dt){ game.update(dt); } );
            renderer.draw();

            c1 = std::chrono::steady_clock::now();
        }




    }

    return 0;
}
