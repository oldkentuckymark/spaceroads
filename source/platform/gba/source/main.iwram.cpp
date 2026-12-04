#include <gba.h>

#include <cstdint>

#include "ffr.hpp"
#include "mesh.hpp"
#include "level.hpp"
#include "renderer.hpp"
#include "game.hpp"

#define KEY_A        0x0001
#define KEY_B        0x0002
#define KEY_SELECT   0x0004
#define KEY_START    0x0008
#define KEY_RIGHT    0x0010
#define KEY_LEFT     0x0020
#define KEY_UP       0x0040
#define KEY_DOWN     0x0080
#define KEY_R        0x0100
#define KEY_L        0x0200

#define KEY_MASK     0xFC00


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
    ffm::vec3 modelPos{0.0_fx, 0.0_fx, 0.0_fx};
    ffm::fixed32 camYawSin, camYawCos;
    ffm::fixed32 modelYawSin, modelYawCos;
};


class Context final : public ffr::BaseContext<Context, VertexFunction>
{
public:

    constexpr static uint32_t RENDER_WIDTH = 160;
    constexpr static uint32_t RENDER_HEIGHT = 128;

    Context()
    {
        // Enable Vblank Interrupt to allow VblankIntrWait
        irqEnable(IRQ_VBLANK);
        SetMode( MODE_5 | BG2_ON );

        REG_BG2CNT |= BG_WRAP;

        // Set the top-left pivot point to 0
        REG_BG2X = 0;
        REG_BG2Y = 0;

        // Calculate 8.8 matrix coefficients
        constexpr int16_t scale_x = static_cast<int16_t>((RENDER_WIDTH * 256) / SCREEN_WIDTH);   // 160/240 * 256 = 170 (0x00AA)
        constexpr int16_t scale_y = static_cast<int16_t>((RENDER_HEIGHT * 256) / SCREEN_HEIGHT); // 128/160 * 256 = 204 (0x00CC)

        // Load values into the GBA transform engine registers
        REG_BG2PA = scale_x; // Horizontal scaling step
        REG_BG2PB = 0;       // Horizontal shearing (none)
        REG_BG2PC = 0;       // Vertical shearing (none)
        REG_BG2PD = scale_y; // Vertical scaling step

        setScreenSize(RENDER_WIDTH, RENDER_HEIGHT);
        setNearZ(1.0_fx);
        setAspectRatio(1.5_fx);
    }

    inline void clear(uint16_t color = 0)
    {
        // Duplicate the 16-bit color across a 32-bit word
        volatile uint32_t fill_color32 = (static_cast<uint32_t>(color) << 16) | color;

        // Mode 5 total transfer count: 160 * 128 = 20,480 pixels = 10,240 32-bit words
        constexpr uint16_t WORD_COUNT = (RENDER_WIDTH * RENDER_HEIGHT) / 2;

        // Safe uintptr_t conversion compatible with modern C++ compilers
        REG_DMA3SAD = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(const_cast<uint32_t*>(&fill_color32)));
        REG_DMA3DAD = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(const_cast<uint16_t*>(vram)));

        // DMA32 is the native libgba constant for 32-bit transfer mode
        REG_DMA3CNT = WORD_COUNT | DMA_ENABLE | DMA32 | DMA_SRC_FIXED | DMA_DST_INC;
    }

    inline void present()
    {
        VBlankIntrWait();
        flipPage();
    }

    inline void plot(int16_t x, int16_t y, uint16_t c)
    {
        vram[(y * RENDER_WIDTH) + x] = c;
    }

    inline void lineHorizontal(int16_t x0, int16_t y0, int16_t x1, uint16_t color)
    {
        if(y0 < 0) { return; }
        if(y0 >= render_height_) { return; }
        if(x0 > x1) std::swap(x0, x1);


        if(x0 < 0) { x0 = 0; }
        if(x0 >= render_width_) { x0 = render_width_ - 1; }
        if(x1 < 0) { x1 = 0; }
        if(x1 >= render_width_) { x1 = render_width_ - 1; }

        uint16_t* p_16 = const_cast<uint16_t*>(&vram[y0 * RENDER_WIDTH + x0]);
        int32_t count = x1 - x0 + 1;

        // 1. Align pointer to 32-bit boundary (4 bytes) if starting on an odd halfword
        if (reinterpret_cast<uintptr_t>(p_16) & 2)
        {
            *p_16++ = color;
            --count;
        }

        // 2. Perform 32-bit writes for pairs of pixels
        if (count >= 2)
        {
            uint32_t const color32 = (static_cast<uint32_t>(color) << 16) | color;
            uint32_t* p_32 = reinterpret_cast<uint32_t*>(p_16);

            int32_t words = count >> 1;
            count &= 1; // Remaining odd pixel

            while (words--)
            {
                *p_32++ = color32;
            }

            p_16 = reinterpret_cast<uint16_t*>(p_32);
        }

        // 3. Handle trailing leftover pixel
        if (count > 0)
        {
            *p_16 = color;
        }
    }

private:

    volatile uint16_t * FB = (uint16_t*)0x6000000;
    volatile uint16_t * BB = (uint16_t*)0x600A000;

    volatile uint16_t * vram = BB;

    inline void flipPage()
    {
        if (REG_DISPCNT & 0x10)
        {
            REG_DISPCNT &= ~0x10; // Show Frame 0
            vram = BB;
        }
        else
        {
            REG_DISPCNT |= 0x10;  // Show Frame 1
            vram = FB;
        }
    }
};




uint32_t getKeyState(uint16_t key_code)
{
    return !(key_code & (REG_KEYINPUT | KEY_MASK) );
}


class GameTimer
{
public:
    using u16 = std::uint16_t;
    using u32 = std::uint32_t;

    static constexpr u32 kMinHz      = 10;
    static constexpr u32 kMaxHz      = 60;
    static constexpr u32 kTimerHz    = 16'777'216 / 64;   // 262,144 ticks/sec
    static constexpr u32 kMaxCatchup = 5;
    static constexpr u32 kMaxElapsed = kTimerHz / 4;      // clamp to 250 ms

    static_assert(std::uint64_t{kMaxElapsed} * kMaxHz < UINT32_MAX,
                  "accumulator would overflow");

    explicit constexpr GameTimer(u32 hz) noexcept
        : hz_{std::clamp(hz, kMinHz, kMaxHz)},
        dt_{ffm::fixed32::fromRaw(static_cast<std::int32_t>((65'536u + hz_ / 2) / hz_))} {}

    void start() noexcept {
        tm2_h() = 0;
        tm3_h() = 0;
        tm2_l() = 0;
        tm3_l() = 0;
        tm3_h() = kCascade | kEnable;
        tm2_h() = kFreq64 | kEnable;
        reset();
    }

    void reset() noexcept {
        last_ = read_ticks();
        acc_  = 0;
    }

    [[nodiscard]] u32 poll() noexcept {
        const u32 now     = read_ticks();
        const u32 elapsed = std::min(now - last_, kMaxElapsed);
        last_ = now;

        acc_ += elapsed * hz_;

        u32 n = 0;
        while (acc_ >= kTimerHz && n < kMaxCatchup) {
            acc_ -= kTimerHz;
            ++n;
        }
        if (n == kMaxCatchup) acc_ = 0;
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
        return ffm::fixed32::fromRaw(static_cast<std::int32_t>(
            (static_cast<std::uint64_t>(acc_) << 16) / kTimerHz));
    }

private:
    static constexpr u16 kFreq64  = 1;
    static constexpr u16 kCascade = 1 << 2;
    static constexpr u16 kEnable  = 1 << 7;

    static volatile u16& reg(std::uintptr_t addr) noexcept {
        return *reinterpret_cast<volatile u16*>(addr);
    }
    static volatile u16& tm2_l() noexcept { return reg(0x0400'0108); }
    static volatile u16& tm2_h() noexcept { return reg(0x0400'010A); }
    static volatile u16& tm3_l() noexcept { return reg(0x0400'010C); }
    static volatile u16& tm3_h() noexcept { return reg(0x0400'010E); }

    [[nodiscard]] static u32 read_ticks() noexcept {
        u16 hi, lo, hi2;
        do {
            hi  = tm3_l();
            lo  = tm2_l();
            hi2 = tm3_l();
        } while (hi != hi2);
        return (static_cast<u32>(hi) << 16) | lo;
    }

    u32      hz_;
    ffm::fixed32  dt_;
    u32      last_ = 0;
    u32      acc_  = 0;
};


int main(void)
{
    //fast rom access and prefetch ON
    *reinterpret_cast<volatile std::uint16_t*>(0x04000204) = 0x4317;

    // Set up the interrupt handlers
    irqInit();
    //irqSet( IRQ_VBLANK, VblankInterrupt);

    GameTimer timer{30};
    timer.start();
    Game game;
    Renderer<Context> renderer;


    renderer.setPlayer(&game.player());
    renderer.setPlayerMesh(Mesh::SHIP_MESH);
    renderer.setLevel(&level0);
    renderer.setCamera(game.getCamera());

    std::array<bool,10> inputs{};

    while (true)
    {


        if(bool doinput = true)
        {
            inputs[0] = getKeyState(KEY_A);
            inputs[1] = getKeyState(KEY_B);
            inputs[2] = getKeyState(KEY_SELECT);
            inputs[3] = getKeyState(KEY_START);
            inputs[4] = getKeyState(KEY_RIGHT);
            inputs[5] = getKeyState(KEY_LEFT);
            inputs[6] = getKeyState(KEY_UP);
            inputs[7] = getKeyState(KEY_DOWN);
            inputs[8] = getKeyState(KEY_R);
            inputs[9] = getKeyState(KEY_L);
        }


        game.processInputs(inputs);
        //game.update(1.0_fx);
        timer.run( [&](ffm::fixed32 dt){ game.update(dt); } );
        renderer.draw();
    }

    return 0;
}

