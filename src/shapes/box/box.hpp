#pragma once

#include "../AShape.hpp"
#include "libconfig.h++"

namespace shapes::box {

class Box : public AShape {
public:
    Box(const libconfig::Setting &cfg);
    ~Box() = default;

    std::optional<hitRecord::HitRecord> hit(raytracer::Ray &ray) const override;
    color_t getColor(const hitRecord::HitRecord &record) const override;

    void createBoundingBox() override;
private:
    Vector3f min_;
    Vector3f max_;
};

extern "C" {
    void registerPlugin();
}

} // namespace shapes::box
