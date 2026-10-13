#pragma once

#include "../AShape.hpp"
#include <libconfig.h++>

namespace shapes::torus {

class Torus : public shapes::AShape {
public:
    Torus(const libconfig::Setting& cfg);
    ~Torus() = default;

    std::optional<hitRecord::HitRecord> hit(raytracer::Ray& ray) const override;
    color_t getColor(const hitRecord::HitRecord& record) const override;
    void createBoundingBox() override;

    float major_radius_;
    float minor_radius_;
};

extern "C" {
void registerPlugin();
}

} // namespace shapes::torus
