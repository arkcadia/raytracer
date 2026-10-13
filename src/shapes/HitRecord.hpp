#pragma once

#include "../Vector.hpp"

namespace hitRecord {

struct HitRecord {
    float t_;
    Vector3f point_;
    Vector3f normal_;
    bool frontFace_;
    void *data_;
};

} // namespace hitRecord
