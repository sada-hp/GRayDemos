#include "Math/EllipsoidMath.hpp"

constexpr double Radius = GEllipsoid::Rg;
enum CubeSide
{
    Up,
    Bottom,
    Left,
    Right,
    Forward,
    Back
};

CubeSide GetSide(glm::dvec3 dir);

// glm::vec2 GlobalToUV(glm::dvec3 origin, glm::dvec3 position)
// {
//     throw std::runtime_error("not implemented");
// }

// glm::vec2 GlobalToUV(glm::dvec3 origin, glm::dvec3 position, uint32_t layer)
// {
//     throw std::runtime_error("not implemented");
// }

