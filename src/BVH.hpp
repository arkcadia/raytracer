#pragma once

#include <memory>
#include <optional>
#include <vector>
#include "AABB.hpp"
#include "Ray.hpp"
#include "shapes/IShape.hpp"
namespace bvh {

class BVH {
public:
    BVH(std::vector<std::shared_ptr<shapes::IShape>>& shapes, int start, int end);
    ~BVH() = default;

    void clear();
    std::optional<shapes::HitResult> willIntersect(raytracer::Ray& ray, float t_max = std::numeric_limits<float>::infinity());
    bool isLeaf() { return shape_ != nullptr; }

private:
    std::shared_ptr<BVH> left_;
    std::shared_ptr<BVH> right_;
    aabb::AABB bounds_;
    std::shared_ptr<shapes::IShape> shape_ = nullptr;
};

} // namespace bvh
