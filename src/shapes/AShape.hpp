#pragma once

#include "IShape.hpp"
#include "../Color.hpp"
#include "../Vector.hpp"
#include "../AABB.hpp"
#include "../materials/IMaterial.hpp"
#include <memory>

namespace shapes {

class AShape : public shapes::IShape {
public:
    AShape() = default;
    ~AShape() override = default;

    aabb::AABB &getBoundingBox() override { return bounding_box_; }

    bool isEmissive() const override { return false; }

    Vector3f position_;
    color_t color_;
    Vector3f rotation_;

    std::shared_ptr<materials::IMaterial> getMaterial() const override { return material_; }

    void setMaterial(std::shared_ptr<materials::IMaterial> mat) override
    {
        material_ = std::move(mat);
    }

    std::shared_ptr<materials::IMaterial> material_;
    aabb::AABB bounding_box_;
};

}  // namespace shapes
