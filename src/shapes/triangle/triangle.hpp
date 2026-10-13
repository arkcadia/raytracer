#pragma once

#include "../AShape.hpp"
#include <libconfig.h++>

namespace shapes::triangle {

class Triangle: public AShape {
public:
    Triangle(const libconfig::Setting &cfg);
    Triangle(
        const Vector3f &a,
        const Vector3f &b,
        const Vector3f &c,
        const Vector3f &normal);
    ~Triangle() = default;

    void createBoundingBox() override;

    std::optional<hitRecord::HitRecord> hit(raytracer::Ray &ray) const override;
    color_t getColor(const hitRecord::HitRecord &record) const override;

    void precompute(const Vector3f &normal);

private:
    Vector3f a_;
    Vector3f b_;
    Vector3f c_;

    // precomputed values for faster rendering
    Vector3f ab_;
    Vector3f ac_;
    Vector3f normal_;
};

extern "C" {
    void registerPlugin();
}

} // namespace shapes::triangle
