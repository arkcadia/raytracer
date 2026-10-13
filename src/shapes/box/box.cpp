#include "box.hpp"
#include "../../ShapeRegistry.hpp"
#include "../../commons.hpp"

namespace shapes::box {

Box::Box(const libconfig::Setting &cfg)
{
    min_ = parsePosition(cfg["min"]);
    max_ = parsePosition(cfg["max"]);
    rotation_ = parseRotation(cfg);
    color_ = parseColor(cfg["color"]);
}

void Box::createBoundingBox() {
    bounding_box_ = aabb::AABB(min_ * 2, max_ * 2);
}

std::optional<hitRecord::HitRecord> Box::hit(raytracer::Ray &ray) const
{
    const Vector3f center = (min_ + max_) * 0.5f;

    Vector3f localOrigin    = inverseRotateVector(ray.origin() - center, rotation_);
    Vector3f localDirection = inverseRotateVector(ray.direction(), rotation_);

    Vector3f lmin = min_ - center;
    Vector3f lmax = max_ - center;

    float tmin = (lmin.x_ - localOrigin.x_) / localDirection.x_;
    float tmax = (lmax.x_ - localOrigin.x_) / localDirection.x_;
    if (tmin > tmax) std::swap(tmin, tmax);

    float tymin = (lmin.y_ - localOrigin.y_) / localDirection.y_;
    float tymax = (lmax.y_ - localOrigin.y_) / localDirection.y_;
    if (tymin > tymax) std::swap(tymin, tymax);

    if ((tmin > tymax) || (tymin > tmax)) return std::nullopt;
    if (tymin > tmin) tmin = tymin;
    if (tymax < tmax) tmax = tymax;

    float tzmin = (lmin.z_ - localOrigin.z_) / localDirection.z_;
    float tzmax = (lmax.z_ - localOrigin.z_) / localDirection.z_;
    if (tzmin > tzmax) std::swap(tzmin, tzmax);

    if ((tmin > tzmax) || (tzmin > tmax)) return std::nullopt;
    if (tzmin > tmin) tmin = tzmin;
    if (tzmax < tmax) tmax = tzmax;

    float t = 0.0f;
    if (tmin > 0)      t = tmin;
    else if (tmax > 0) t = tmax;
    else               return std::nullopt;

    hitRecord::HitRecord record;
    record.t_     = t;
    record.point_ = ray.origin() + t * ray.direction();

    const Vector3f localPoint  = localOrigin + t * localDirection;
    const Vector3f extent      = (lmax - lmin) * 0.5f;
    const Vector3f d = Vector3f(
        std::fabs(localPoint.x_ / extent.x_),
        std::fabs(localPoint.y_ / extent.y_),
        std::fabs(localPoint.z_ / extent.z_)
    );

    Vector3f localNormal;
    if (d.x_ >= d.y_ && d.x_ >= d.z_)
        localNormal = Vector3f(localPoint.x_ > 0 ? 1.0f : -1.0f, 0.0f, 0.0f);
    else if (d.y_ >= d.x_ && d.y_ >= d.z_)
        localNormal = Vector3f(0.0f, localPoint.y_ > 0 ? 1.0f : -1.0f, 0.0f);
    else
        localNormal = Vector3f(0.0f, 0.0f, localPoint.z_ > 0 ? 1.0f : -1.0f);

    Vector3f outwardNormal = rotateVector(localNormal, rotation_);

    record.frontFace_ = dot(ray.direction(), outwardNormal) < 0.0f;
    record.normal_    = record.frontFace_ ? outwardNormal : -outwardNormal;
    return record;
}

color_t Box::getColor(const hitRecord::HitRecord &record) const {
    (void)record;
    return color_;
}

extern "C" void registerPlugin() {
    ShapeRegistry::instance().registerShape("box",
        [](const libconfig::Setting &cfg) {
            return std::make_shared<Box>(cfg);
        }
    );
}

} // namespace shapes::box
