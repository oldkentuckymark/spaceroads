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
        auto& campos = ctx.getVertexFunction().camPos;
        campos = current_player_->position + ffm::vec3{0.0_fx,2.0_fx,-2.0_fx};
        campos.x = 0.5_fx;
        campos = current_player_->position + ffm::vec3{0.0_fx,1.5_fx,-2.1_fx};
        campos.x = 3.5_fx;

        int16_t const pz = static_cast<int16_t>(current_player_->position.z) / 2;

        for(int16_t z = pz + DRAW_DISTANCE; z >= pz-1; --z)
        {

            if(z < 0) {break;}
            if((z-pz) == 1) {ctx.setClipMode(ffr::PolygonClipMode::Accurate);}
            if(z >= current_level_->getLength()) {continue;}


            for(int16_t x = 0; x < ILevel::LEVEL_WIDTH; ++x)
            {
                auto const & cell {current_level_->getCell(x,z)};
                if( cell.collision != Cell::Collision::Empty )
                {
                    ctx.getVertexFunction().modelPos = {ffm::fixed32(static_cast<int16_t>(x-3)),0.0_fx,ffm::fixed32(static_cast<int16_t>(z*2))};
                    ctx.getVertexFunction().modelPos = {ffm::fixed32(static_cast<int16_t>(x)),0.0_fx,ffm::fixed32(static_cast<int16_t>(z*2))};
                    auto const colptr{current_level_->getCellColorBufferPtr(x,z)};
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

        if(true || current_player_->position.y < 1.0_fx)
        {
            ctx.getVertexFunction().modelPos = current_player_->position;
            ctx.setColorPointer(sizeof(Vertex), &Mesh::SHIP_MESH.data()->color);
            ctx.setVertexPointer(3,sizeof(Vertex),Mesh::SHIP_MESH.data());
            ctx.drawArray(ffr::DrawType::Triangles,0,Mesh::SHIP_MESH.size());
        }

        for(int16_t z = pz + DRAW_DISTANCE; z >= pz; --z)
        {
            if(z < 0) {break;}
            if(z >= current_level_->getLength()) {continue;}


            for(int16_t x = 0; x < ILevel::LEVEL_WIDTH; ++x)
            {
                auto const & cell {current_level_->getCell(x,z)};
                if( cell.collision != Cell::Collision::Empty )
                {
                    ctx.getVertexFunction().modelPos = {ffm::fixed32(static_cast<int16_t>(x-3)),0.0_fx,ffm::fixed32(static_cast<int16_t>(z*2))};
                    ctx.getVertexFunction().modelPos = {ffm::fixed32(static_cast<int16_t>(x)),0.0_fx,ffm::fixed32(static_cast<int16_t>(z*2))};
                    auto const colptr{current_level_->getCellColorBufferPtr(x,z)};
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

    static constexpr size_t DRAW_DISTANCE = 4;

};


#endif // RENDERER_HPP
