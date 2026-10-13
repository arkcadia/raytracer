#pragma once

#include "../IMaterial.hpp"

namespace materials
{

class water : public IMaterial
{
public:
  /// @param depth_color - RGB color at surface (typically blue/cyan)
  /// @param transparency - 0.0 (opaque) to 1.0 (fully transparent)
  /// @param wave_intensity - Controls roughness/ripple effect (0.0 to 1.0)
  water(const color_t& depth_color = {50, 150, 200, 255},
        float transparency = 0.7f,
        float wave_intensity = 0.3f);

  color_t shade(const LightingContext& ctx) const override;

  float reflectivity() const override;

private:
  color_t depth_color_;
  float transparency_;
  float wave_intensity_;

  /// Fresnel equation for water (dielectric)
  float fresnel_dielectric(float cos_theta) const;
};

}  // namespace materials
