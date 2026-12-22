#pragma once

#include "ffm.hpp"
#include "ffp.hpp"

class Player
{
public:

    ffm::vec3 position, velocity;

    ffm::vec3 const maxVelocity{1.0_fx,1.0_fx,1.0_fx};
    ffm::fixed32 const zAcceleration{0.1_fx};
    ffm::fixed32 const jumpAcceleration{0003_fx};

    ffp::AABB bBox{ {0.0_fx,0.0_fx,0.0_fx}, {0.5_fx,0.25_fx,1.0_fx} };


    bool isJumping{false};
    bool isFalling{false};


private:


};
