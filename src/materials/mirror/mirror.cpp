#include <algorithm>
#include <cmath>

#include "mirror.hpp"

namespace materials
{

Mirror::Mirror(float reflectivity, int shininess)
    : reflectivity_(reflectivity)
    , shininess_(shininess)
{
}

color_t Mirror::shade(const LightingContext& ctx) const
{
  float ndotl    = std::max(0.0f, (float)dot(ctx.normal, ctx.to_light));

  Vector3f half  = unit_vector(ctx.to_light + ctx.to_camera);
  float ndoth    = std::max(0.0f, (float)dot(ctx.normal, half));
  float spec     = std::pow(ndoth, (float)shininess_);

  float brightness = ctx.light_brightness;
  float lr = ctx.light_color.r_ / 255.0f;
  float lg = ctx.light_color.g_ / 255.0f;
  float lb = ctx.light_color.b_ / 255.0f;

  float dr = ctx.base_color.r_ * ndotl * lr * brightness;
  float dg = ctx.base_color.g_ * ndotl * lg * brightness;
  float db = ctx.base_color.b_ * ndotl * lb * brightness;

  float sr = 255.0f * spec * lr * brightness;
  float sg = 255.0f * spec * lg * brightness;
  float sb = 255.0f * spec * lb * brightness;

  return {
      static_cast<uint8_t>(std::min(255.0f, dr + sr)),
      static_cast<uint8_t>(std::min(255.0f, dg + sg)),
      static_cast<uint8_t>(std::min(255.0f, db + sb)),
      255
  };
}

float Mirror::reflectivity() const
{
  return reflectivity_;
}

}  // namespace materials
