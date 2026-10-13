#pragma once

#include "../IMaterial.hpp"

namespace materials
{

class matte : public IMaterial
{
public:
  explicit matte(float roughness = 0.8f);

  color_t shade(const LightingContext& ctx) const override;

  float reflectivity() const override;

private:
  float roughness_;
};

}  // namespace materials
