#pragma once

#include "../Color.hpp"
#include "../Vector.hpp"

namespace materials
{

struct LightingContext
{
  Vector3f normal;
  Vector3f to_light;
  Vector3f to_camera;
  color_t base_color;
  color_t light_color;
  float light_brightness;
};

class IMaterial
{
public:
  virtual ~IMaterial() = default;

  virtual color_t shade(const LightingContext& ctx) const = 0;

  virtual float reflectivity() const { return 0.0f; }
};

}  // namespace materials
