#pragma once

#include "../AShape.hpp"
#include <libconfig.h++>

namespace shapes::cone {

    class Cone : public shapes::AShape {
        public:
            Cone(const libconfig::Setting& cfg);
            ~Cone() = default;

            std::optional<hitRecord::HitRecord> hit(raytracer::Ray& ray) const override;
            color_t getColor(const hitRecord::HitRecord& record) const override;
            void createBoundingBox() override;

            float radius_;
            float height_;
    };

    extern "C" {
    void registerPlugin();
    }

} // namespace shapes::cone
