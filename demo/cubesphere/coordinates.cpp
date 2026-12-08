#include "coordinates.hpp"

CubeSide GetSide(glm::dvec3 dir)
{
    if (abs(dir.y) > abs(dir.x) && abs(dir.y) > abs(dir.z))
    {
        return dir.y > 0
                   ? CubeSide::Up
                   : CubeSide::Bottom;
    }
    else if (abs(dir.x) > abs(dir.y) && abs(dir.x) > abs(dir.z))
    {
        return dir.x > 0
                   ? CubeSide::Right
                   : CubeSide::Left;
    }
    else if (abs(dir.z) > abs(dir.y) && abs(dir.z) > abs(dir.y))
    {
        return dir.z > 0
                   ? CubeSide::Forward
                   : CubeSide::Back;
    }
    return CubeSide::Up;
    // throw std::runtime_error("unknown error");
}
