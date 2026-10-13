#include "Light.hpp"

namespace light {

Light::Light(const Vector3f &pos, float brightness)
    : position_(pos), brightness_(brightness)
{
}

Light::Light(shapes::IShape &shape)
    : shape_(std::shared_ptr<shapes::IShape>(&shape, [](shapes::IShape *){})),
      position_({0, 0, 0})
{
}

Light::Light(std::shared_ptr<shapes::IShape> &shape)
    : shape_(shape), position_({0, 0, 0})
{
}

} // namespace light
