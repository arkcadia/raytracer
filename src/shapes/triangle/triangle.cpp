#include <cstdint>
#include <cstdlib>
#include "triangle.hpp"
#include "../../ShapeRegistry.hpp"
#include "../../commons.hpp"

namespace shapes::triangle {

Triangle::Triangle(const libconfig::Setting &cfg)
{
    position_ = parsePosition(cfg);

    a_ = parsePosition(cfg["a"]);
    b_ = parsePosition(cfg["b"]);
    c_ = parsePosition(cfg["c"]);

    color_ = parseColor(cfg["color"]);

    rotation_ = parseRotation(cfg);

    precompute(Vector3f());
}

Triangle::Triangle(
    const Vector3f &a,
    const Vector3f &b,
    const Vector3f &c,
    const Vector3f &normal
): a_(a), b_(b), c_(c)
{
    color_ = {255, 255, 255, 255};

    precompute(normal);
}

void Triangle::precompute(const Vector3f &normal)
{
    ab_ = b_ - a_;
    ac_ = c_ - a_;
    if (normal.length() > 1e-6f)
        normal_ = unit_vector(normal);
    else
        normal_ = unit_vector(cross(ab_, ac_));
}

void Triangle::createBoundingBox()
{
    bounding_box_ = aabb::AABB(
        min(a_, min(b_, c_)),
        max(a_, max(b_, c_))
    );
}

std::optional<hitRecord::HitRecord> Triangle::hit(raytracer::Ray &ray) const
{
    const Vector3f h = cross(ray.direction(), ac_);
    const float det = dot(ab_, h);

    if (std::fabs(det) < 1e-8f)
        return std::nullopt;

    const float inv_det = 1.0f / det;
    const Vector3f ao = ray.origin() - a_;
    const float u = dot(ao, h) * inv_det;

    if (u < 0.0f || u > 1.0f)
        return std::nullopt;

    const Vector3f q = cross(ao, ab_);
    const float v = dot(ray.direction(), q) * inv_det;

    if (v < 0.0f || u + v > 1.0f)
        return std::nullopt;

    const float t = dot(ac_, q) * inv_det;

    if (t < 1e-4f)
        return std::nullopt;

    hitRecord::HitRecord record;
    record.t_ = t;
    record.point_ = ray.at(t);
    record.frontFace_ = dot(ray.direction(), normal_) < 0.0f;
    record.normal_ = record.frontFace_ ? normal_ : -normal_;
    return record;
}

color_t Triangle::getColor(const hitRecord::HitRecord &record) const
{
    (void)record;
    return color_;
}

extern "C" void registerPlugin() {
    ShapeRegistry::instance().registerShape("triangle",
        [](const libconfig::Setting &cfg) {
            return std::make_shared<Triangle>(cfg);
        }
    );
}

} // namespace shapes::triangle
