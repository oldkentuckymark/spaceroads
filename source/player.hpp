#pragma once

#include "ffm.hpp"
#include "ffp.hpp"

class Player
{
public:

    ffm::vec3 position, velocity;
    ffm::vec3 maxVelocity{1.0_fx,1.0_fx,1.0_fx};

    ffm::fixed32 acceleration{0.1_fx};
    ffm::fixed32 xSpeed{3.0_fx};

    ffp::AABB bBox{ {0.0_fx,0.0_fx,0.0_fx}, {0.5_fx,0.25_fx,1.0_fx} };

private:


};
