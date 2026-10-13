#pragma once

#include <cstdint>

typedef struct color_s {
    uint8_t r_;
    uint8_t g_;
    uint8_t b_;
    uint8_t a_;
} color_t;

inline color_t operator*(const color_t &c, float t)
{
    color_t color;

    color.r_ = c.r_ * t;
    color.g_ = c.g_ * t;
    color.b_ = c.b_ * t;
    color.a_ = 255;

    return color;
}
