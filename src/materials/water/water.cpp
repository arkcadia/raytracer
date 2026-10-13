#include <algorithm>
#include <cmath>

#include "water.hpp"

namespace materials
{

water::water(const color_t& depth_color,
             float transparency,
             float wave_intensity)
    : depth_color_(depth_color)
    , transparency_(std::max(0.0f, std::min(1.0f, transparency)))
    , wave_intensity_(std::max(0.0f, std::min(1.0f, wave_intensity)))
{
}

color_t water::shade(const LightingContext& ctx) const
{
  Vector3f N = ctx.normal;
  Vector3f L = ctx.to_light;
  Vector3f V = ctx.to_camera;

  float ndotl = std::max(0.0f, (float)dot(N, L));
  float ndotv = std::max(0.0f, (float)dot(N, V));

  // Fresnel effect: water becomes more reflective at grazing angles
  float fresnel = fresnel_dielectric(ndotv);

  Vector3f light_rgb = {ctx.light_color.r_ / 255.0f,
                        ctx.light_color.g_ / 255.0f,
                        ctx.light_color.b_ / 255.0f};
  Vector3f water_color = {depth_color_.r_ / 255.0f,
                          depth_color_.g_ / 255.0f,
                          depth_color_.b_ / 255.0f};
  float brightness = ctx.light_brightness;
  Vector3f diffuse = water_color * ndotl * brightness;

  // water surface light
  Vector3f half = unit_vector(L + V);
  float ndoth = std::max(0.0f, (float)dot(N, half));

  // wave intensity
  float shininess = 32.0f * (1.0f - wave_intensity_);
  float spec = std::pow(ndoth, shininess);
  Vector3f specular = light_rgb * spec * brightness;
  // transparency
  Vector3f result = {diffuse.x_ + specular.x_ * fresnel * 0.5f,
                     diffuse.y_ + specular.y_ * fresnel * 0.5f,
                     diffuse.z_ + specular.z_ * fresnel * 0.5f};

  // apply transparency
  Vector3f final = {result.x_ * (1.0f - transparency_)
                        + water_color.x_ * transparency_ * fresnel,
                    result.y_ * (1.0f - transparency_)
                        + water_color.y_ * transparency_ * fresnel,
                    result.z_ * (1.0f - transparency_)
                        + water_color.z_ * transparency_ * fresnel};
  return {static_cast<uint8_t>(std::min(255.0f, final.x_ * 255.0f)),
          static_cast<uint8_t>(std::min(255.0f, final.y_ * 255.0f)),
          static_cast<uint8_t>(std::min(255.0f, final.z_ * 255.0f)),
          255};
}

float water::reflectivity() const
{
  return 0.2f + transparency_ * 0.3f;
}

float water::fresnel_dielectric(float cos_theta) const
{
  const float F0 = 0.02f;
  float one_minus_cos = 1.0f - cos_theta;
  float one_minus_cos_sq = one_minus_cos * one_minus_cos;

  return F0 + (1.0f - F0) * one_minus_cos_sq * one_minus_cos_sq * one_minus_cos;
}

}  // namespace materials
