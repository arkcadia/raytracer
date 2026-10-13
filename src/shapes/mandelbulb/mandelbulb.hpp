#pragma once

#include "../AShape.hpp"
#include <libconfig.h++>

namespace shapes::mandelbulb {

class Mandelbulb: public AShape {
public:
    Mandelbulb(const libconfig::Setting &cfg);
    ~Mandelbulb() = default;

    std::optional<hitRecord::HitRecord> hit(raytracer::Ray &ray) const override;
    color_t getColor(const hitRecord::HitRecord &record) const override;

    void createBoundingBox() override;
private:
    float power_;
};

extern "C" {
    void registerPlugin();
}

} // namespace shapes::mandelbulb
