#include <algorithm>
#include <cmath>

#include "matte.hpp"

namespace materials
{

matte::matte(float roughness)
    : roughness_(std::max(0.0f, std::min(1.0f, roughness)))
{
}

color_t matte::shade(const LightingContext& ctx) const
{
  Vector3f N = ctx.normal;
  Vector3f L = ctx.to_light;

  float ndotl = std::max(0.0f, (float)dot(N, L));

  Vector3f base_rgb = {ctx.base_color.r_ / 255.0f,
                       ctx.base_color.g_ / 255.0f,
                       ctx.base_color.b_ / 255.0f};

  Vector3f light_rgb = {ctx.light_color.r_ / 255.0f,
                        ctx.light_color.g_ / 255.0f,
                        ctx.light_color.b_ / 255.0f};

  float ambient = roughness_ * 0.1f;
  float brightness = ctx.light_brightness;

  float r = base_rgb.x_ * light_rgb.x_ * (ndotl + ambient) * brightness;
  float g = base_rgb.y_ * light_rgb.y_ * (ndotl + ambient) * brightness;
  float b = base_rgb.z_ * light_rgb.z_ * (ndotl + ambient) * brightness;

  return {static_cast<uint8_t>(std::min(255.0f, r * 255.0f)),
          static_cast<uint8_t>(std::min(255.0f, g * 255.0f)),
          static_cast<uint8_t>(std::min(255.0f, b * 255.0f)),
          255};
}

float matte::reflectivity() const
{
  return 0.0f;
}

}  // namespace materials
