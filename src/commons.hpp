#pragma once

#include <cmath>
#include <memory>
#include <vector>
#include <libconfig.h++>
#include "Color.hpp"
#include "materials/IMaterial.hpp"

inline double degrees_to_radians(double degrees) {
    return degrees * M_PI / 180.0;
}

using pixel_map = std::vector<std::vector<color_t>>;

constexpr float inv3 = 1.0f / 3.0f;

color_t parseColor(const libconfig::Setting &cfg);
Vector3f parsePosition(const libconfig::Setting &cfg);
Vector3f parseRotation(const libconfig::Setting &cfg);
std::shared_ptr<materials::IMaterial> parseMaterial(const libconfig::Setting &cfg);
