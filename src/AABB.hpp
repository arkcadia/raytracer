#pragma once

#include "Vector.hpp"
#include "Ray.hpp"

namespace aabb {

class AABB {
public:
    explicit AABB() = default;
    explicit AABB(const Vector3f& min, const Vector3f& max);
    ~AABB() = default;

    bool willRayIntersect(raytracer::Ray& ray, float t_max) const;
    int longestAxis() const;

    Vector3f min_;
    Vector3f max_;
};

AABB surrounding(const AABB& a, const AABB& b);

} // namespace aabb
