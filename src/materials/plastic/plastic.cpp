#include <algorithm>
#include <cmath>

#include "plastic.hpp"

namespace materials
{

Plastic::Plastic(float diffuse_strength, float specular_strength, int shininess)
    : diffuse_strength_(diffuse_strength)
    , specular_strength_(specular_strength)
    , shininess_(shininess)
{
}

color_t Plastic::shade(const LightingContext& ctx) const
{
  // Lambertian
  float diff = std::max(0.0f, (float)dot(ctx.normal, ctx.to_light));

  // Blinn-Phong
  Vector3f half = unit_vector(ctx.to_light + ctx.to_camera);
  float ndoth = std::max(0.0f, (float)dot(ctx.normal, half));
  float spec = std::pow(ndoth, (float)shininess_);

  float brightness = ctx.light_brightness;
  float lr = ctx.light_color.r_ / 255.0f;
  float lg = ctx.light_color.g_ / 255.0f;
  float lb = ctx.light_color.b_ / 255.0f;

  float r = ctx.base_color.r_ * lr * diff * diffuse_strength_ * brightness
      + 255.0f * lr * spec * specular_strength_ * brightness;
  float g = ctx.base_color.g_ * lg * diff * diffuse_strength_ * brightness
      + 255.0f * lg * spec * specular_strength_ * brightness;
  float b = ctx.base_color.b_ * lb * diff * diffuse_strength_ * brightness
      + 255.0f * lb * spec * specular_strength_ * brightness;

  return {static_cast<uint8_t>(std::min(255.0f, r)),
          static_cast<uint8_t>(std::min(255.0f, g)),
          static_cast<uint8_t>(std::min(255.0f, b)),
          255};
}

}  // namespace materials
