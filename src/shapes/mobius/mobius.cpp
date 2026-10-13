#include "mobius.hpp"
#include "../../ShapeRegistry.hpp"
#include "../../commons.hpp"
#include "../triangle/triangle.hpp"
#include <cmath>
#include <vector>

namespace shapes::mobius {

using shapes::triangle::Triangle;

Mobius::Mobius(const libconfig::Setting& cfg) {
    position_ = parsePosition(cfg);
    R_ = 5.0f;
    cfg.lookupValue("R", R_);
    w_ = 2.0f;
    cfg.lookupValue("w", w_);
    color_ = parseColor(cfg["color"]);

    if (cfg.exists("rotation")) {
        const auto& rot = cfg["rotation"];
        int rx = 0, ry = 0, rz = 0;
        rot.lookupValue("x", rx);
        rot.lookupValue("y", ry);
        rot.lookupValue("z", rz);
        rotation_ = Vector3f((float)degrees_to_radians(rx), 
                             (float)degrees_to_radians(ry), 
                             (float)degrees_to_radians(rz));
    }

    generateMesh(120, 20);
}

void Mobius::generateMesh(int steps_u, int steps_v) {
    auto get_point = [&](float u, float v) {
        float cos_u = std::cos(u);
        float sin_u = std::sin(u);
        float cos_u2 = std::cos(u / 2.0f);
        float sin_u2 = std::sin(u / 2.0f);

        float x = (R_ + v * cos_u2) * cos_u;
        float y = (R_ + v * cos_u2) * sin_u;
        float z = v * sin_u2;

        return rotateVector(Vector3f(x, y, z), rotation_) + position_;
    };

    for (int i = 0; i < steps_u; ++i) {
        float u1 = (float)i * (2.0f * (float)M_PI / steps_u);
        float u2 = (float)(i + 1) * (2.0f * (float)M_PI / steps_u);

        for (int j = 0; j < steps_v; ++j) {
            float v1 = -w_ + (float)j * (2.0f * w_ / steps_v);
            float v2 = -w_ + (float)(j + 1) * (2.0f * w_ / steps_v);

            Vector3f p1 = get_point(u1, v1);
            Vector3f p2 = get_point(u1, v2);
            Vector3f p3 = get_point(u2, v1);
            Vector3f p4 = get_point(u2, v2);

            auto t1 = std::make_shared<Triangle>(p1, p2, p3, Vector3f());
            t1->color_ = color_;
            triangles_.push_back(t1);
            auto t2 = std::make_shared<Triangle>(p2, p4, p3, Vector3f());
            t2->color_ = color_;
            triangles_.push_back(t2);
        }
    }
}

void Mobius::createBoundingBox() {
    if (triangles_.empty()) return;

    triangles_[0]->createBoundingBox();
    bounding_box_ = triangles_[0]->getBoundingBox();
    for (size_t i = 1; i < triangles_.size(); ++i) {
        triangles_[i]->createBoundingBox();
        bounding_box_ = aabb::surrounding(bounding_box_, triangles_[i]->getBoundingBox());
    }
}

std::optional<hitRecord::HitRecord> Mobius::hit(raytracer::Ray& ray) const {
    std::optional<hitRecord::HitRecord> best_hit = std::nullopt;
    float closest_so_far = std::numeric_limits<float>::infinity();

    for (const auto& tri : triangles_) {
        if (auto hit = tri->hit(ray)) {
            if (hit->t_ < closest_so_far) {
                closest_so_far = hit->t_;
                best_hit = hit;
            }
        }
    }
    return best_hit;
}

color_t Mobius::getColor(const hitRecord::HitRecord& rec) const {
    return color_;
}

extern "C" void registerPlugin() {
    ShapeRegistry::instance().registerShape("mobius", [](const libconfig::Setting& cfg) {
        return std::make_shared<Mobius>(cfg);
    });
}

} // namespace shapes::mobius