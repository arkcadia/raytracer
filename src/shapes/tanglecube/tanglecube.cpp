#include <algorithm>
#include <cmath>
#include "tanglecube.hpp"
#include "../../ShapeRegistry.hpp"
#include "../../commons.hpp"

namespace shapes::tanglecube {

Tanglecube::Tanglecube(const libconfig::Setting &cfg)
{
    position_ = parsePosition(cfg);
    rotation_ = parseRotation(cfg);
    color_    = parseColor(cfg["color"]);

    scale_ = 1.0f;
    if (cfg.exists("scale")) {
        float s = 1.0f;
        if (!cfg.lookupValue("scale", s)) {
            int si = 1;
            cfg.lookupValue("scale", si);
            s = (float)si;
        }
        scale_ = s;
    }
}

static float tanglecubeDE(const Vector3f& p)
{
    float x = p.x_, y = p.y_, z = p.z_;
    
    float f = (x*x*x*x - 5.0f*x*x)
            + (y*y*y*y - 5.0f*y*y)
            + (z*z*z*z - 5.0f*z*z)
            + 10.0f;

    float gx = 4.0f*x*x*x - 10.0f*x;
    float gy = 4.0f*y*y*y - 10.0f*y;
    float gz = 4.0f*z*z*z - 10.0f*z;
    
    float grad_len = std::sqrt(gx*gx + gy*gy + gz*gz);

    return f / (grad_len + 1e-6f);
}

void Tanglecube::createBoundingBox()
{
    float half = 3.0f * scale_;
    bounding_box_ = aabb::AABB(
        Vector3f(position_.x_ - half, position_.y_ - half, position_.z_ - half),
        Vector3f(position_.x_ + half, position_.y_ + half, position_.z_ + half)
    );
}

std::optional<hitRecord::HitRecord> Tanglecube::hit(raytracer::Ray& ray) const
{
    const float BOUNDING_RADIUS = 4.0f * scale_;
    const float MAX_DIST        = 100.0f;
    const float SURF_DIST       = 1e-4f;
    const int   MAX_STEPS       = 400;

    Vector3f dir = unit_vector(ray.direction());

    Vector3f oc  = ray.origin() - position_;
    float    hb  = dot(oc, dir);
    float    c   = dot(oc, oc) - BOUNDING_RADIUS * BOUNDING_RADIUS;
    float    disc = hb * hb - c;
    
    if (disc < 0.0f) return std::nullopt;

    float t = std::max(0.0f, -hb - std::sqrt(disc));

    for (int step = 0; step < MAX_STEPS; step++) {
        Vector3f p       = ray.origin() + dir * t;
        Vector3f local_p = inverseRotateVector(p - position_, rotation_) / scale_;

        float dist = tanglecubeDE(local_p) * scale_;

        if (std::abs(dist) < SURF_DIST) {
            hitRecord::HitRecord record;
            record.t_     = t;
            record.point_ = p;

            const float eps = 1e-4f;
            Vector3f nx = Vector3f(eps, 0.0f, 0.0f);
            Vector3f ny = Vector3f(0.0f, eps, 0.0f);
            Vector3f nz = Vector3f(0.0f, 0.0f, eps);
            
            Vector3f local_normal = unit_vector(Vector3f(
                tanglecubeDE(local_p + nx) - tanglecubeDE(local_p - nx),
                tanglecubeDE(local_p + ny) - tanglecubeDE(local_p - ny),
                tanglecubeDE(local_p + nz) - tanglecubeDE(local_p - nz)
            ));
            
            Vector3f normal = unit_vector(rotateVector(local_normal, rotation_));

            record.frontFace_ = dot(dir, normal) < 0.0f;
            record.normal_    = record.frontFace_ ? normal : -normal;

            return record;
        }

        t += std::abs(dist) * 0.5f;
        
        if (t > MAX_DIST) break;
    }
    return std::nullopt;
}

color_t Tanglecube::getColor(const hitRecord::HitRecord &record) const
{
    Vector3f N     = record.normal_;
    Vector3f light = unit_vector(Vector3f(1.0f, 1.0f, 1.0f));
    float diffuse  = std::max(0.0f, (float)dot(N, light));
    
    float intensity = 0.2f + 0.8f * diffuse;

    return {
        static_cast<uint8_t>(std::clamp(color_.r_ * intensity, 0.0f, 255.0f)),
        static_cast<uint8_t>(std::clamp(color_.g_ * intensity, 0.0f, 255.0f)),
        static_cast<uint8_t>(std::clamp(color_.b_ * intensity, 0.0f, 255.0f)),
        255
    };
}

extern "C" void registerPlugin() {
    ShapeRegistry::instance().registerShape("tanglecube",
        [](const libconfig::Setting &cfg) {
            return std::make_shared<Tanglecube>(cfg);
        }
    );
}

} // namespace shapes::tanglecube