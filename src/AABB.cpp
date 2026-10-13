#include <algorithm>
#include "AABB.hpp"
#include "Ray.hpp"
#include "Vector.hpp"

namespace aabb {

AABB::AABB(const Vector3f& min, const Vector3f& max): min_(min), max_(max)
{}

bool AABB::willRayIntersect(raytracer::Ray& ray, float t_max) const {
    float t_min = 0.001f;
    for (int a = 0; a < 3; a++) {
        float inv_d = 1.0f / ray.direction()[a];
        float t0 = (min_[a] - ray.origin()[a]) * inv_d;
        float t1 = (max_[a] - ray.origin()[a]) * inv_d;
        if (inv_d < 0) std::swap(t0, t1);
        t_min = std::max(t_min, t0);
        t_max = std::min(t_max, t1);
        if (t_max <= t_min) return false;
    }
    return true;
}

int AABB::longestAxis() const {
    Vector3f size = max_ - min_;
    if (size.x_ > size.y_ && size.x_ > size.z_) return 0;
    if (size.y_ > size.z_) return 1;
    return 2;
}

AABB surrounding(const AABB& a, const AABB& b) {
    return AABB(
        min(a.min_, b.min_),
        max(a.max_, b.max_)
    );
}

} // namespace aabb
