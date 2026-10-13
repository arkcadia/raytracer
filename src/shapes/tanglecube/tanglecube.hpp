#pragma once

#include "../AShape.hpp"
#include <libconfig.h++>

namespace shapes::tanglecube {

class Tanglecube: public AShape {
public:
    Tanglecube(const libconfig::Setting &cfg);
    ~Tanglecube() = default;

    std::optional<hitRecord::HitRecord> hit(raytracer::Ray &ray) const override;
    color_t getColor(const hitRecord::HitRecord &record) const override;

    void createBoundingBox() override;
private:
    float scale_;
};

extern "C" {
    void registerPlugin();
}

} // namespace shapes::tanglecube
