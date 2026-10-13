#pragma once

#include "../AShape.hpp"
#include <libconfig.h++>

namespace shapes::sphere {

class Sphere : public shapes::AShape {
public:
    Sphere(const libconfig::Setting &cfg);
    Sphere(Vector3f position, float radius, color_t color, bool emissive = false);
    ~Sphere() = default;

    bool isEmissive() const override;

    void createBoundingBox() override;

    std::optional<hitRecord::HitRecord> hit(raytracer::Ray &ray) const override;
    color_t getColor(const hitRecord::HitRecord &record) const override;

private:
    float radius_;
    bool emissive_ = false;
};

extern "C" {
    void registerPlugin();
}

} // namespace shapes::sphere
