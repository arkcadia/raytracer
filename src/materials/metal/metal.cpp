#include <algorithm>
#include <cmath>

#include "metal.hpp"

namespace materials
{

metal::metal(float roughness, float metallic)
    : roughness_(std::max(0.01f, std::min(1.0f, roughness)))
    , metallic_(std::max(0.0f, std::min(1.0f, metallic)))
{
}

color_t metal::shade(const LightingContext& ctx) const
{
  Vector3f N = ctx.normal;
  Vector3f L = ctx.to_light;
  Vector3f V = ctx.to_camera;
  float ndotl = std::max(0.0f, (float)dot(N, L));
  float ndotv = std::max(0.0f, (float)dot(N, V));
  if (ndotl < 0.001f || ndotv < 0.001f) {
    return {0, 0, 0, 255};
  }
  Vector3f H = unit_vector(L + V);
  float ndoth = std::max(0.001f, (float)dot(N, H));
  float ldoth = std::max(0.001f, (float)dot(L, H));
  Vector3f base_rgb = {ctx.base_color.r_ / 255.0f,
                       ctx.base_color.g_ / 255.0f,
                       ctx.base_color.b_ / 255.0f};
  Vector3f light_rgb = {ctx.light_color.r_ / 255.0f,
                        ctx.light_color.g_ / 255.0f,
                        ctx.light_color.b_ / 255.0f};
  Vector3f F = fresnel(ldoth, base_rgb);
  float D = ggx_distribution(ndoth, roughness_);
  float G = geometry_smith(ndotl, ndotv, roughness_);
  float denominator = 4.0f * ndotl * ndotv;
  float specular = (D * G) / std::max(0.001f, denominator);
  Vector3f diffuse = base_rgb * (1.0f - metallic_);
  Vector3f spec_color = {F.x_ * specular, F.y_ * specular, F.z_ * specular};

  float brightness = ctx.light_brightness;

  float r = (diffuse.x_ * ndotl + spec_color.x_) * light_rgb.x_ * brightness;
  float g = (diffuse.y_ * ndotl + spec_color.y_) * light_rgb.y_ * brightness;
  float b = (diffuse.z_ * ndotl + spec_color.z_) * light_rgb.z_ * brightness;

  return {static_cast<uint8_t>(std::min(255.0f, r * 255.0f)),
          static_cast<uint8_t>(std::min(255.0f, g * 255.0f)),
          static_cast<uint8_t>(std::min(255.0f, b * 255.0f)),
          255};
}

float metal::reflectivity() const
{
  return metallic_;
}

Vector3f metal::fresnel(float cos_theta, const Vector3f& base_color) const
{
  Vector3f F0 = {0.04f + base_color.x_ * (metallic_ - 0.04f),
                 0.04f + base_color.y_ * (metallic_ - 0.04f),
                 0.04f + base_color.z_ * (metallic_ - 0.04f)};

  float one_minus_cos = 1.0f - cos_theta;
  float one_minus_cos_sq = one_minus_cos * one_minus_cos;

  return {F0.x_
              + (1.0f - F0.x_) * one_minus_cos_sq * one_minus_cos_sq
                  * one_minus_cos,
          F0.y_
              + (1.0f - F0.y_) * one_minus_cos_sq * one_minus_cos_sq
                  * one_minus_cos,
          F0.z_
              + (1.0f - F0.z_) * one_minus_cos_sq * one_minus_cos_sq
                  * one_minus_cos};
}

float metal::ggx_distribution(float ndoth, float roughness) const
{
  // GGX/Trowbridge-Reitz microfacet distribution
  float a = roughness * roughness;
  float a2 = a * a;
  float denom = ndoth * ndoth * (a2 - 1.0f) + 1.0f;
  return a2 / (3.14159265f * denom * denom);
}

float metal::geometry_smith(float ndotl, float ndotv, float roughness) const
{
  // Schlick-GGX geometry function
  float r = (roughness + 1.0f) * (roughness + 1.0f) / 8.0f;
  float ggx_l = ndotl / (ndotl * (1.0f - r) + r);
  float ggx_v = ndotv / (ndotv * (1.0f - r) + r);
  return ggx_l * ggx_v;
}

}  // namespace materials
