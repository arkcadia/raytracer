#include <algorithm>
#include "mandelbulb.hpp"
#include "../../ShapeRegistry.hpp"
#include "../../commons.hpp"

namespace shapes::mandelbulb {

Mandelbulb::Mandelbulb(const libconfig::Setting &cfg)
{
    position_ = parsePosition(cfg);

    power_ = (int)cfg["p"];

    rotation_ = parseRotation(cfg);

    color_ = parseColor(cfg["color"]);
}

// Distance estimator for the Mandelbulb
static float mandelbulbDE(const Vector3f& pos, int power, int max_iter = 10)
{
    Vector3f z = pos;
    float dr = 1.0f;
    float r  = 0.0f;

    for (int i = 0; i < max_iter; i++) {
        r = z.length();
        if (r > 2.0f) break;

        float theta = std::acos(z.z_ / r);
        float phi   = std::atan2(z.y_, z.x_);
        dr = std::min(std::pow(r, power - 1) * power * dr + 1.0f, 1e10);

        float zr = std::pow(r, power);
        theta *= power;
        phi *= power;

        float sin_theta = std::sin(theta);
        z = zr * Vector3f(
            sin_theta * std::cos(phi),
            sin_theta * std::sin(phi),
            std::cos(theta)
        ) + pos;
    }

    return 0.5f * std::log(r) * r / dr;
}

void Mandelbulb::createBoundingBox()
{
    bounding_box_ = aabb::AABB(
        Vector3f(position_.x_ - 2.0f, position_.y_ - 2.0f, position_.z_ - 2.0f),
        Vector3f(position_.x_ + 2.0f, position_.y_ + 2.0f, position_.z_ + 2.0f)
    );
}

std::optional<hitRecord::HitRecord> Mandelbulb::hit(raytracer::Ray& ray) const
{
    const float BOUNDING_RADIUS = 1.5f;
    const float MAX_DIST = 200.0f;
    const float SURF_DIST = 1e-3f;
    const int   MAX_STEPS = 300;

    Vector3f dir = unit_vector(ray.direction());

    Vector3f oc = ray.origin() - this->position_;
    float hb   = dot(oc, dir);
    float c    = dot(oc, oc) - BOUNDING_RADIUS * BOUNDING_RADIUS;
    float disc = hb * hb - c;
    if (disc < 0.0f)
        return std::nullopt;

    float t = std::max(0.0f, -hb - std::sqrt(disc));

    for (int step = 0; step < MAX_STEPS; step++) {
        Vector3f p = ray.origin() + dir * t;
        Vector3f local_p = p - this->position_;

        float dist = mandelbulbDE(local_p, this->power_);

        if (dist < SURF_DIST) {
            hitRecord::HitRecord record;
            record.t_ = t;
            record.point_ = p;

            const float eps = 1e-4f;
            Vector3f normal = unit_vector(Vector3f(
                mandelbulbDE(local_p + Vector3f(eps, 0.0f, 0.0f), this->power_) - mandelbulbDE(local_p - Vector3f(eps, 0.0f, 0.0f), this->power_),
                mandelbulbDE(local_p + Vector3f(0.0f, eps, 0.0f), this->power_) - mandelbulbDE(local_p - Vector3f(0.0f, eps, 0.0f), this->power_),
                mandelbulbDE(local_p + Vector3f(0.0f, 0.0f, eps), this->power_) - mandelbulbDE(local_p - Vector3f(0.0f, 0.0f, eps), this->power_)
            ));

            record.frontFace_ = dot(dir, normal) < 0.0f;
            record.normal_ = record.frontFace_ ? normal : -normal;

            return record;
        }

        t += dist * 0.75f;
        if (t > MAX_DIST) break;
    }
    return std::nullopt;
}

color_t Mandelbulb::getColor(const hitRecord::HitRecord &record) const
{
    Vector3f N = record.normal_;

    Vector3f light = unit_vector(Vector3f(1.0f, 1.0f, -1.0f));
    float diffuse = std::max(0.0, dot(N, light));

    float intensity = 0.1f + 0.9f * diffuse;

    float r = this->color_.r_ * intensity;
    float g = this->color_.g_ * intensity;
    float b = this->color_.b_ * intensity;

    return {
        static_cast<uint8_t>(std::min(255.0f, r)),
        static_cast<uint8_t>(std::min(255.0f, g)),
        static_cast<uint8_t>(std::min(255.0f, b)),
        255
    };
}

extern "C" void registerPlugin() {
    ShapeRegistry::instance().registerShape("mandelbulb",
        [](const libconfig::Setting &cfg) {
            return std::make_shared<Mandelbulb>(cfg);
        }
    );
}

} // namespace shapes::mandelbulb
