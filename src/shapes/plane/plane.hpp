#pragma once

#include "../AShape.hpp"
#include <libconfig.h++>

namespace shapes::plane {

class Plane: public AShape {
public:
    Plane(const libconfig::Setting &cfg);
    ~Plane() = default;

    void createBoundingBox() override;

    std::optional<hitRecord::HitRecord> hit(raytracer::Ray &ray) const override;
    color_t getColor(const hitRecord::HitRecord &record) const override;

private:
    Vector3f axis_;
};

extern "C" {
    void registerPlugin();
}

} // namespace shapes::plane
