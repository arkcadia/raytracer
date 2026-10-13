#pragma once

#include "../IMaterial.hpp"

namespace materials
{

// lambertian diffuse + Blinn-Phong specular.
class Plastic : public IMaterial
{
public:
  // diffuse_strength : how strongly the base color responds to direct light
  // (0-1) specular_strength: intensity of the white specular highlight (0-1)
  // shininess        : sharpness of the highlight; higher = glossier
  explicit Plastic(float diffuse_strength = 0.8f,
                   float specular_strength = 0.5f,
                   int shininess = 64);

  color_t shade(const LightingContext& ctx) const override;

private:
  float diffuse_strength_;
  float specular_strength_;
  int shininess_;
};

}  // namespace materials
