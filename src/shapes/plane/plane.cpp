#include <cfloat>
#include "plane.hpp"
#include "../../ShapeRegistry.hpp"
#include "../../commons.hpp"

namespace shapes::plane {

Plane::Plane(const libconfig::Setting &cfg)
{
    std::string axis = cfg["axis"];

    if (axis == "X")
        axis_ = {1, 0, 0};
    if (axis == "Y")
        axis_ = {0, 1, 0};
    if (axis == "Z")
        axis_ = {0, 0, 1};

    float position = 0;
    try { position = (int)cfg["position"]; }
    catch (...) { position = cfg.lookup("position"); }

    position_ = axis_ * position;

    rotation_ = parseRotation(cfg);

    color_ = parseColor(cfg["color"]);
}

void Plane::createBoundingBox()
{
    float epsilon = 1e-4f;
    float inf = 1e9f;

    Vector3f half(
        axis_.x_ != 0 ? epsilon : inf,
        axis_.y_ != 0 ? epsilon : inf,
        axis_.z_ != 0 ? epsilon : inf
    );

    bounding_box_ = aabb::AABB(
        Vector3f(position_.x_ - half.x_, position_.y_ - half.y_, position_.z_ - half.z_),
        Vector3f(position_.x_ + half.x_, position_.y_ + half.y_, position_.z_ + half.z_)
    );
}

std::optional<hitRecord::HitRecord> Plane::hit(raytracer::Ray &ray) const
{
    float denom = dot(axis_, ray.direction());

    if (std::fabs(denom) < 1e-6f)
        return std::nullopt;

    float t = dot(axis_, this->position_ - ray.origin()) / denom;

    if (t < 0)
        return std::nullopt;

    hitRecord::HitRecord record;
    record.t_ = t;
    record.point_ = ray.origin() + t * ray.direction();
    record.frontFace_ = dot(ray.direction(), axis_) < 0.0f;
    record.normal_ = record.frontFace_ ? axis_ : -axis_;
    return record;
}

color_t Plane::getColor(const hitRecord::HitRecord &record) const
{
    (void)record;
    return color_;
}

extern "C" void registerPlugin() {
    ShapeRegistry::instance().registerShape("plane",
        [](const libconfig::Setting &cfg) {
            return std::make_shared<Plane>(cfg);
        }
    );
}

} // namespace shapes::plane
