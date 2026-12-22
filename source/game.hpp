#ifndef GAME_HPP
#define GAME_HPP

#include "player.hpp"
#include "level.hpp"
#include "camera.hpp"

class Game
{
public:
    Game()
    {
        player_.position.x = 3.5_fx;
    }

    ~Game()
    {

    }


    auto setCurrentLevel(ILevel const * lvl) -> void
    {
        current_level_ = lvl;

    }

    auto player() -> Player&
    {
        return player_;
    }

    auto getCamera() -> Camera*
    {
        return &camera_;
    }

    auto processInputs(std::array<bool, 10> const & inputs) -> void
    {
        constexpr size_t A = 0;
        constexpr size_t B = 1;
        constexpr size_t SELECT = 2;
        constexpr size_t START = 3;
        constexpr size_t RIGHT = 4;
        constexpr size_t LEFT = 5;
        constexpr size_t UP = 6;
        constexpr size_t DOWN = 7;
        constexpr size_t R = 8;
        constexpr size_t L = 9;

        if(inputs[UP])
        {
            player_.velocity.z += player_.zAcceleration;
        }
        if(inputs[DOWN])
        {
            player_.velocity.z -= player_.zAcceleration;
        }
        if(inputs[RIGHT])
        {
            player_.velocity.x += player_.maxVelocity.x;
        }
        if(inputs[LEFT])
        {
            player_.velocity.x -= player_.maxVelocity.x;
        }

        if(inputs[A])
        {
            if(!player_.isJumping && !player_.isFalling)
            {
                player_.velocity.y += player_.jumpAcceleration;


                player_.isJumping = true;
            }
        }




        if(inputs[L])
        {
            camera_.yaw = camera_.yaw - 0.5_fx;
        }
        if(inputs[R])
        {
            camera_.yaw = camera_.yaw + 0.5_fx;
        }

    }

    auto update(ffm::fixed32 const dt) -> void
    {

        //simulate
        player_.velocity.y -= current_level_->getGravity();







        if(player_.velocity.x > player_.maxVelocity.x) {player_.velocity.x = player_.maxVelocity.x;}
        if(player_.velocity.y > player_.maxVelocity.y) {player_.velocity.y = player_.maxVelocity.y;}
        if(player_.velocity.z > player_.maxVelocity.z) {player_.velocity.z = player_.maxVelocity.z;}
        if(player_.velocity.x < -player_.maxVelocity.x) {player_.velocity.x = -player_.maxVelocity.x;}
        if(player_.velocity.y < -player_.maxVelocity.y) {player_.velocity.y = -player_.maxVelocity.y;}
        if(player_.velocity.z < -player_.maxVelocity.z) {player_.velocity.z = -player_.maxVelocity.z;}

        player_.position = player_.position + (player_.velocity * dt);


        player_.velocity.x = 0.0_fx;



        //check colliiosns and game state, then resolve

        //gather 4 touching cells to player
        //int16_t gridx = ffm::fixed32::floor(player_.position.x);
        //int16_t gridz = ffm::fixed32::floor(player_.position.z) / 2;

        int16_t startGX = ffm::fixed32::floor(player_.bBox.min.x + player_.position.x);
        int16_t endGX   = ffm::fixed32::floor(player_.bBox.max.x + player_.position.x);
        int16_t startGZ = ffm::fixed32::floor((player_.bBox.min.z + player_.position.z).halved());
        int16_t endGZ   = ffm::fixed32::floor((player_.bBox.max.z + player_.position.z).halved());

        for (int16_t y = startGZ; y <= endGZ; ++y)
        {

            for (int16_t x = startGX; x <= endGX; ++x)
            {
                if(current_level_->isInBounds(x, y) && current_level_->getCell(x, y).collision != Cell::Collision::Empty)
                {
                    player_.position = player_.position + ffp::intersect(player_.bBox, {0.1_fx,0.1_fx,0.1_fx});
                }
            }
        }


       camera_.position = player_.position + ffm::vec3{0.0_fx, 1.0_fx, -1.5_fx};
    }

private:
    Player player_;
    ILevel const* current_level_{nullptr};

    Camera camera_;
};



#endif // GAME_HPP
