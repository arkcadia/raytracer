#include "cone.hpp"
#include "../../ShapeRegistry.hpp"
#include "../../commons.hpp"

#include <cmath>
#include <limits>

namespace shapes::cone {

Cone::Cone(const libconfig::Setting& cfg)
{
    position_ = parsePosition(cfg);

    radius_ = (int)cfg["r"];

    if (cfg.exists("h"))
        height_ = (int)cfg["h"];
    else
        height_ = (int)cfg["height"];

    rotation_ = parseRotation(cfg);

    color_ = parseColor(cfg["color"]);
}

std::optional<hitRecord::HitRecord> Cone::hit(raytracer::Ray& ray) const
{
    float epsilon = 1e-4f;
    Vector3f origin = inverseRotateVector(ray.origin() - position_, rotation_);
    Vector3f dir = inverseRotateVector(ray.direction(), rotation_);

    float best_t = std::numeric_limits<float>::infinity();
    Vector3f outward_normal;
    bool hit_found = false;

    float h = height_;
    float k = radius_ / h;
    float oy = origin.y_;
    float ox = origin.x_;
    float oz = origin.z_;
    float dx = dir.x_;
    float dy = dir.y_;
    float dz = dir.z_;

    float a = dx * dx + dz * dz - k * k * dy * dy;
    float b = 2.0f * (ox * dx + oz * dz + k * k * (h - oy) * dy);
    float c = ox * ox + oz * oz - k * k * (h - oy) * (h - oy);

    if (a > epsilon || a < -epsilon) {
        float quarter_delta = b * b - 4.0f * a * c;

        if (quarter_delta >= 0.0f) {
            float sqrt_delta = std::sqrt(quarter_delta);
            float inv_2a = 1.0f / (2.0f * a);
            float t_candidates[2] = { (-b - sqrt_delta) * inv_2a, (-b + sqrt_delta) * inv_2a };

            for (float t : t_candidates) {
                if (t <= epsilon || t >= best_t)
                    continue;

                float y = origin.y_ + t * dir.y_;
                if (y < 0.0f || y > h)
                    continue;

                Vector3f local_point = origin + t * dir;
                outward_normal = unit_vector(Vector3f(local_point.x_, k * k * (h - y), local_point.z_));
                best_t = t;
                hit_found = true;
            }
        }
    }

    if (dir.y_ > epsilon || dir.y_ < -epsilon) {
        float t = (0.0f - origin.y_) / dir.y_;
        if (t > epsilon && t < best_t) {
            Vector3f local_point = origin + t * dir;
            float px = local_point.x_;
            float pz = local_point.z_;

            if (px * px + pz * pz <= radius_ * radius_) {
                outward_normal = Vector3f(0.0f, -1.0f, 0.0f);
                best_t = t;
                hit_found = true;
            }
        }
    }

    if (!hit_found)
        return std::nullopt;

    hitRecord::HitRecord record;
    record.t_ = best_t;
    Vector3f local_point = origin + best_t * dir;
    record.point_ = position_ + rotateVector(local_point, rotation_);
    Vector3f world_normal = rotateVector(outward_normal, rotation_);
    record.frontFace_ = dot(ray.direction(), world_normal) < 0.0;
    record.normal_ = record.frontFace_ ? world_normal : -world_normal;
    return record;
}

color_t Cone::getColor(const hitRecord::HitRecord& record) const {
    (void)record;
    return color_;
}

void Cone::createBoundingBox() {
    Vector3f min_point = position_ - Vector3f(radius_, 0.0f, radius_);
    Vector3f max_point = position_ + Vector3f(radius_, height_, radius_);

    bounding_box_ = aabb::AABB(min_point, max_point);
}

extern "C" void registerPlugin() {
    ShapeRegistry::instance().registerShape(
        "cone", [](const libconfig::Setting& cfg) { return std::make_shared<Cone>(cfg); });
}

} // namespace shapes::cone
