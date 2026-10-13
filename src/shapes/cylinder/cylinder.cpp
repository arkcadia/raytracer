#include "cylinder.hpp"
#include "../../ShapeRegistry.hpp"
#include "../../commons.hpp"
#include <cmath>
#include <limits>

namespace shapes::cylinder {

Cylinder::Cylinder(const libconfig::Setting& cfg)
{
    position_ = parsePosition(cfg);

    radius_ = (int)cfg["r"];

    if (cfg.exists("h"))
        height_ = (int)cfg["h"];
    else
        height_ = (int)cfg["height"];

    std::string axis = cfg["axis"];

    if (axis == "X")
        axis_ = { 1, 0, 0 };
    if (axis == "Y")
        axis_ = { 0, 1, 0 };
    if (axis == "Z")
        axis_ = { 0, 0, 1 };

    rotation_ = parseRotation(cfg);

    color_ = parseColor(cfg["color"]);
}

void Cylinder::createBoundingBox() {
    float half_height = height_ * 0.5f;

    Vector3f axis_extent(
        std::abs(axis_.x_) * half_height,
        std::abs(axis_.y_) * half_height,
        std::abs(axis_.z_) * half_height);

    Vector3f radius_extent(
        (1.0f - std::abs(axis_.x_)) * radius_,
        (1.0f - std::abs(axis_.y_)) * radius_,
        (1.0f - std::abs(axis_.z_)) * radius_);

    Vector3f half = Vector3f(
        axis_extent.x_ + radius_extent.x_,
        axis_extent.y_ + radius_extent.y_,
        axis_extent.z_ + radius_extent.z_);

    bounding_box_ = aabb::AABB(
        Vector3f(position_.x_ - half.x_, position_.y_ - half.y_, position_.z_ - half.z_),
        Vector3f(position_.x_ + half.x_, position_.y_ + half.y_, position_.z_ + half.z_));
}

std::optional<hitRecord::HitRecord> Cylinder::hit(raytracer::Ray& ray) const {
    constexpr float epsilon = 1e-4f;
    const float half_height = height_ * 0.5f;
    const Vector3f up = unit_vector(axis_);

    const Vector3f u = unit_vector(
        std::abs(up.x_) < 0.9f ? cross(up, Vector3f(1.f, 0.f, 0.f)) : cross(up, Vector3f(0.f, 1.f, 0.f)));
    const Vector3f v = cross(up, u);

    const Vector3f oc = ray.origin() - position_;

    const float oc_up = dot(oc, up);
    const float dir_up = dot(ray.direction(), up);
    const float oc_u = dot(oc, u), oc_v = dot(oc, v);
    const float dir_u = dot(ray.direction(), u), dir_v = dot(ray.direction(), v);

    float best_t = std::numeric_limits<float>::infinity();
    Vector3f outward_normal;
    bool hit_found = false;

    const float a = dir_u * dir_u + dir_v * dir_v;
    if (a > epsilon) {
        const float half_b = oc_u * dir_u + oc_v * dir_v;
        const float c = oc_u * oc_u + oc_v * oc_v - radius_ * radius_;
        const float quarter_disc = half_b * half_b - a * c;

        if (quarter_disc >= 0.f) {
            const float sqrt_d = std::sqrt(quarter_disc);
            const float inv_a = 1.f / a;

            for (int sign : { -1, 1 }) {
                const float t = (-half_b + sign * sqrt_d) * inv_a;
                if (t <= epsilon || t >= best_t)
                    continue;

                const float along = oc_up + t * dir_up;
                if (along < -half_height || along > half_height)
                    continue;

                const Vector3f pt = ray.at(t);
                const Vector3f to_pt = pt - position_;
                const float proj = dot(to_pt, up);
                outward_normal = unit_vector(to_pt - proj * up);
                best_t = t;
                hit_found = true;
                break;
            }

            if (!hit_found) {
                const float t = (-half_b + sqrt_d) * inv_a;
                if (t > epsilon && t < best_t) {
                    const float along = oc_up + t * dir_up;
                    if (along >= -half_height && along <= half_height) {
                        const Vector3f pt = ray.at(t);
                        const Vector3f to_pt = pt - position_;
                        outward_normal = unit_vector(to_pt - dot(to_pt, up) * up);
                        best_t = t;
                        hit_found = true;
                    }
                }
            }
        }
    }

    if (std::abs(dir_up) > epsilon) {
        for (int i = 0; i < 2; ++i) {
            const float cap_offset = (i == 0) ? -half_height : half_height;
            const float t = (cap_offset - oc_up) / dir_up;
            if (t <= epsilon || t >= best_t)
                continue;

            const Vector3f pt = ray.at(t);
            const Vector3f to_pt = pt - position_;
            const float perp_u = dot(to_pt, u);
            const float perp_v = dot(to_pt, v);
            if (perp_u * perp_u + perp_v * perp_v > radius_ * radius_)
                continue;

            outward_normal = (i == 0) ? Vector3f(-up.x_, -up.y_, -up.z_) : up;
            best_t = t;
            hit_found = true;
        }
    }

    if (!hit_found)
        return std::nullopt;

    hitRecord::HitRecord record;
    record.t_ = best_t;
    record.point_ = ray.at(best_t);
    record.frontFace_ = dot(ray.direction(), outward_normal) < 0.f;
    record.normal_ = record.frontFace_ ? outward_normal : -outward_normal;
    return record;
}

color_t Cylinder::getColor(const hitRecord::HitRecord& record) const {
    (void)record;
    return color_;
}

extern "C" void registerPlugin() {
    ShapeRegistry::instance().registerShape(
        "cylinder", [](const libconfig::Setting& cfg) { return std::make_shared<Cylinder>(cfg); });
}

} // namespace shapes::cylinder
