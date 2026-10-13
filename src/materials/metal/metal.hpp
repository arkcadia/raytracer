#pragma once

#include "../IMaterial.hpp"

namespace materials
{

class metal : public IMaterial
{
public:
  /// @param roughness - 0.0 (mirror-smooth) to 1.0 (very rough)
  /// @param metallic - 0.0 (non-metal) to 1.0 (fully reflective)
  metal(float roughness = 0.2f, float metallic = 0.8f);

  color_t shade(const LightingContext& ctx) const override;

  float reflectivity() const override;

private:
  float roughness_;
  float metallic_;

  /// Fresnel-Schlick approximation for metallic surfaces
  Vector3f fresnel(float cos_theta, const Vector3f& base_color) const;

  /// Microfacet distribution (GGX approximation)
  float ggx_distribution(float ndoth, float roughness) const;

  /// Geometry function for microfacet model
  float geometry_smith(float ndotl, float ndotv, float roughness) const;
};

}  // namespace materials
