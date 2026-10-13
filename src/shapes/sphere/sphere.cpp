#include "sphere.hpp"
#include "../../ShapeRegistry.hpp"
#include "../../commons.hpp"

namespace shapes::sphere {

Sphere::Sphere(const libconfig::Setting &cfg)
{
    position_ = parsePosition(cfg);

    if (!cfg.lookupValue("r", radius_)) {
        int ir = 1;
        cfg.lookupValue("r", ir);
        radius_ = (float)ir;
    }

    rotation_ = parseRotation(cfg);

    color_ = parseColor(cfg["color"]);
    cfg.lookupValue("emissive", emissive_);
}

Sphere::Sphere(Vector3f position, float radius, color_t color, bool emissive)
    : radius_(radius), emissive_(emissive)
{
    position_ = position;
    color_ = color;
}

bool Sphere::isEmissive() const
{
    return emissive_;
}

void Sphere::createBoundingBox()
{
    bounding_box_ = aabb::AABB(
        Vector3f(position_.x_ - radius_, position_.y_ -radius_, position_.z_ -radius_),
        Vector3f(position_.x_ + radius_, position_.y_ + radius_, position_.z_ + radius_)
    );
}

std::optional<hitRecord::HitRecord> Sphere::hit(raytracer::Ray &ray) const
{
    Vector3f oc = ray.origin() - this->position_;
    float a = ray.direction().length_sq();
    float half_b = dot(oc, ray.direction());
    float c = dot(oc, oc) - this->radius_ * this->radius_;
    float quarter_delta = half_b * half_b - a * c;

    if (quarter_delta < 0.0f)
        return std::nullopt;

    float inv_a = 1.0f / a;
    float sqrRootDelta = std::sqrt(quarter_delta);
    float t1 = (-half_b - sqrRootDelta) * inv_a;
    float t2 = (-half_b + sqrRootDelta) * inv_a;
    float t = (t1 > 0.0f) ? t1 : (t2 > 0.0f) ? t2 : -1.0f;

    if (t < 0.0f)
        return std::nullopt;

    hitRecord::HitRecord record;
    record.t_ = t;
    record.point_ = ray.origin() + t * ray.direction();
    Vector3f outwardNormal = (record.point_ - this->position_) / this->radius_;
    record.frontFace_ = dot(ray.direction(), outwardNormal) < 0.0f;
    record.normal_ = record.frontFace_ ? outwardNormal : -outwardNormal;

    return record;
}

color_t Sphere::getColor(const hitRecord::HitRecord &record) const
{
    (void)record;
    return color_;
}

extern "C" void registerPlugin() {
    ShapeRegistry::instance().registerShape("sphere",
        [](const libconfig::Setting &cfg) {
            return std::make_shared<Sphere>(cfg);
        }
    );
}

} // namespace shapes::sphere
