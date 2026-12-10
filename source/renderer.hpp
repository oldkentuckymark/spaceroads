#ifndef RENDERER_HPP
#define RENDERER_HPP

#include "mesh.hpp"
#include "cell.hpp"
#include "player.hpp"
#include "level.hpp"
#include "ffr.hpp"
#include "camera.hpp"

#include <span>
#include <meta>
#include <ranges>

template <class Context>
class Renderer
{
public:
    Renderer() = default;
    ~Renderer() = default;

    auto setPlayer(Player* p) -> void { current_player_ = p; }
    auto setPlayerMesh(std::span<Vertex const> m) -> void { current_ship_mesh_ = m; }
    auto setLevel(ILevel const* level) -> void { current_level_ = level; }
    auto setCamera(Camera * camera) { current_camera_ = camera; }

    auto draw() -> void
    {
        ctx.setFaceCulling(ffr::FaceCullMode::Back);
        ctx.setClipMode(ffr::PolygonClipMode::Trivial);

        ctx.clear();

        //update shader uniforms
        auto& vfn = ctx.getVertexFunction();
        vfn.camPos = current_camera_->position;
        vfn.camYawSin = ffm::singd(current_camera_->yaw);
        vfn.camYawCos = ffm::cosgd(current_camera_->yaw);



        static constexpr uint8_t drawOrders[7][7]
        {
            {6, 5, 4, 3, 2, 1, 0},
            {6, 5, 4, 3, 0, 2, 1},
            {6, 5, 0, 4, 1, 3, 2},
            {0, 6, 1, 5, 2, 4, 3},
            {0, 1, 2, 6, 3, 5, 4},
            {0, 1, 2, 3, 4, 6, 5},
            {0, 1, 2, 3, 4, 5, 6}
        };



        int16_t const pz = static_cast<int16_t>(current_player_->position.z) / 2;
        auto camx = static_cast<int16_t>(current_camera_->position.x);
        if(camx < 0 ) {camx = 0;}
        if(camx > 6) {camx = 6;}
        uint8_t xi = camx;

        for(int16_t z = pz + DRAW_DISTANCE; z >= pz-1; --z)
        {

            if(z < 0) {break;}
            if((z-pz) == 1) {ctx.setClipMode(ffr::PolygonClipMode::Accurate);}
            if(z >= current_level_->getLength()) {continue;}

            for(int16_t x = 0; x < ILevel::LEVEL_WIDTH; ++x)
            {
                auto cx = drawOrders[xi][x];
                auto const & cell {current_level_->getCell(cx,z)};
                if( cell.collision != Cell::Collision::Empty )
                {
                    ctx.getVertexFunction().modelPos = {ffm::fixed32(static_cast<int16_t>(cx)),0.0_fx,ffm::fixed32(static_cast<int16_t>(z*2))};
                    auto const colptr{current_level_->getCellColorBufferPtr(cx,z)};
                    ctx.setColorPointer(0, colptr);
                    ctx.setVertexPointer(3,sizeof(Vertex), Mesh::CELL_MESHES[ static_cast<size_t>(cell.collision) ].data());
                    if(Cell::isTunnel(cell.collision))
                    {
                        if(cell.collision == Cell::Collision::TunnelPlaneLow ||
                            cell.collision == Cell::Collision::TunnelPlaneMid ||
                            cell.collision == Cell::Collision::TunnelPlaneHigh)
                        {
                            ctx.drawArray(ffr::DrawType::Quads,0,4);
                        }
                        else if(cell.collision == Cell::Collision::TunnelBlockLow ||
                                 cell.collision == Cell::Collision::TunnelBlockMid ||
                                 cell.collision == Cell::Collision::TunnelBlockHigh)
                        {
                            ctx.drawArray(ffr::DrawType::Quads,0,16);
                        }
                    }
                    else
                    {

                        ctx.drawArray(ffr::DrawType::Quads,0,Mesh::CELL_MESHES[ static_cast<size_t>(cell.collision)].size());
                    }
                }


            }
        }

        ctx.setClipMode(ffr::PolygonClipMode::Trivial);

        if(true || current_player_->position.y < 1.0_fx)
        {
            ctx.getVertexFunction().modelPos = current_player_->position;
            ctx.setColorPointer(sizeof(Vertex), &Mesh::SHIP_MESH.data()->color);
            ctx.setVertexPointer(3,sizeof(Vertex),Mesh::SHIP_MESH.data());
            ctx.drawArray(ffr::DrawType::Quads,0,Mesh::SHIP_MESH.size());
        }

        for(int16_t z = pz + DRAW_DISTANCE; z >= pz-1; --z)
        {
            if(z < 0) {break;}
            if(z >= current_level_->getLength()) {continue;}
            if((z-pz) == 1) {ctx.setClipMode(ffr::PolygonClipMode::Accurate);}


            for(int16_t x = 0; x < ILevel::LEVEL_WIDTH; ++x)
            {
                auto cx = drawOrders[xi][x];
                auto const & cell {current_level_->getCell(cx,z)};
                if( cell.collision != Cell::Collision::Empty )
                {
                    ctx.getVertexFunction().modelPos = {ffm::fixed32(static_cast<int16_t>(cx)),0.0_fx,ffm::fixed32(static_cast<int16_t>(z*2))};
                    auto const colptr{current_level_->getCellColorBufferPtr(cx,z)};
                    ctx.setColorPointer(0, colptr);
                    ctx.setVertexPointer(3,sizeof(Vertex), Mesh::CELL_MESHES[ static_cast<size_t>(cell.collision) ].data());
                    if(Cell::isTunnel(cell.collision))
                    {
                        if(Cell::isTunnel(cell.collision))
                        {
                            if(cell.collision == Cell::Collision::TunnelPlaneLow ||
                                cell.collision == Cell::Collision::TunnelPlaneMid ||
                                cell.collision == Cell::Collision::TunnelPlaneHigh)
                            {
                                ctx.drawArray(ffr::DrawType::Quads,4,Mesh::CELL_MESHES[ static_cast<size_t>(cell.collision)].size() - 4);
                            }
                            else if(cell.collision == Cell::Collision::TunnelBlockLow ||
                                     cell.collision == Cell::Collision::TunnelBlockMid ||
                                     cell.collision == Cell::Collision::TunnelBlockHigh)
                            {
                                ctx.drawArray(ffr::DrawType::Quads,16,Mesh::CELL_MESHES[ static_cast<size_t>(cell.collision)].size() - 16);
                            }
                        }
                    }

                }

            }
        }





        ctx.present();
    }

    Context ctx;

private:



    ILevel const* current_level_{nullptr};
    Player* current_player_{nullptr};
    std::span<Vertex const> current_ship_mesh_{};
    Camera* current_camera_{nullptr};

    static constexpr size_t DRAW_DISTANCE  = 6;





};


#endif // RENDERER_HPP