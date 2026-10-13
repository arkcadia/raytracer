#include <algorithm>
#include <iostream>
#include <numeric>
#include "BVH.hpp"
#include "Ray.hpp"
#include "shapes/IShape.hpp"

namespace bvh {

BVH::BVH(std::vector<std::shared_ptr<shapes::IShape>>& shapes, int start, int end)
{
    int span = end - start;

    if (span == 0)
        return;

    if (span == 1) {
        shape_  = shapes[start];
        bounds_ = shape_->getBoundingBox();
        return;
    }

    if (span == 2) {
        left_   = std::make_shared<BVH>(shapes, start,     start + 1);
        right_  = std::make_shared<BVH>(shapes, start + 1, end);
        bounds_ = aabb::surrounding(left_->bounds_, right_->bounds_);
        return;
    }

    std::vector<aabb::AABB> boxes(span);
    bounds_ = shapes[start]->getBoundingBox();
    boxes[0] = bounds_;
    for (int i = 1; i < span; i++) {
        boxes[i] = shapes[start + i]->getBoundingBox();
        bounds_  = aabb::surrounding(bounds_, boxes[i]);
    }

    int axis = bounds_.longestAxis();

    std::vector<int> indices(span);
    std::iota(indices.begin(), indices.end(), 0);
    std::sort(indices.begin(), indices.end(),
        [&boxes, axis](int a, int b) {
            return boxes[a].min_[axis] < boxes[b].min_[axis];
        });

    std::vector<std::shared_ptr<shapes::IShape>> sorted(span);
    for (int i = 0; i < span; i++)
        sorted[i] = shapes[start + indices[i]];
    std::copy(sorted.begin(), sorted.end(), shapes.begin() + start);

    int mid = start + span / 2;
    left_   = std::make_shared<BVH>(shapes, start, mid);
    right_  = std::make_shared<BVH>(shapes, mid,   end);
    bounds_ = aabb::surrounding(left_->bounds_, right_->bounds_);
}

std::optional<shapes::HitResult> BVH::willIntersect(raytracer::Ray& ray, float t_max)
{
    if (!bounds_.willRayIntersect(ray, t_max))
        return std::nullopt;

    if (isLeaf()) {
        auto record = shape_->hit(ray);
        if (!record)
            return std::nullopt;
        return shapes::HitResult{shape_, *record};
    }

    std::optional<shapes::HitResult> hit_left  = left_->willIntersect(ray, t_max);
    std::optional<shapes::HitResult> hit_right = right_->willIntersect(ray,
        hit_left ? hit_left->record.t_ : t_max);

    if (hit_right && hit_left)
        return (hit_right->record.t_ < hit_left->record.t_) ? hit_right : hit_left;
    if (hit_right) return hit_right;
    if (hit_left)  return hit_left;
    return std::nullopt;
}

void BVH::clear()
{
    std::vector<std::shared_ptr<BVH>> to_destroy;

    if (left_)
        to_destroy.push_back(std::move(left_));
    if (right_)
        to_destroy.push_back(std::move(right_));
    shape_.reset();

    while (!to_destroy.empty()) {
        auto node = std::move(to_destroy.back());
        to_destroy.pop_back();

        if (node->left_)
            to_destroy.push_back(std::move(node->left_));
        if (node->right_)
            to_destroy.push_back(std::move(node->right_));
        node->shape_.reset();
    }
}

} // namespace bvh
