#pragma once

#include "../AShape.hpp"
#include <libconfig.h++>

namespace shapes::cylinder {

    class Cylinder : public shapes::AShape {
        public:
            Cylinder(const libconfig::Setting& cfg);
            ~Cylinder() = default;

            std::optional<hitRecord::HitRecord> hit(raytracer::Ray& ray) const override;
            color_t getColor(const hitRecord::HitRecord& record) const override;

            void createBoundingBox() override;

            float radius_;
            float height_;

            Vector3f axis_;
    };

    extern "C" {
    void registerPlugin();
    }

} // namespace shapes::cylinder