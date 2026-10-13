#pragma once

#include <memory>
#include <optional>
#include "../Color.hpp"
#include "../Ray.hpp"
#include "HitRecord.hpp"
#include "../AABB.hpp"

namespace materials { class IMaterial; }

namespace shapes
{

class IShape
{
public:

  virtual std::shared_ptr<materials::IMaterial> getMaterial() const = 0;
  virtual void setMaterial(std::shared_ptr<materials::IMaterial>) = 0;
  virtual bool isEmissive() const = 0;

    virtual ~IShape() = default;

    virtual void createBoundingBox() = 0;
    virtual aabb::AABB &getBoundingBox() = 0;

    virtual std::optional<hitRecord::HitRecord> hit(raytracer::Ray &ray) const = 0;
    virtual color_t getColor(const hitRecord::HitRecord &record) const = 0;
};

struct HitResult {
    std::shared_ptr<IShape> shape;
    hitRecord::HitRecord record;
};

}  // namespace shapes
