#pragma once

#include "ffm.hpp"
#include "ffp.hpp"

class Player
{
public:

    ffm::vec3 position, velocity;
    ffm::fixed32 acceleration{0.1_fx};
    ffm::fixed32 xSpeed{3.0_fx};

    ffp::AABB bBox{ {}, {} };

private:


};
