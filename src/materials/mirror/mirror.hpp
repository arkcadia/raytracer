#pragma once

#include "../IMaterial.hpp"

namespace materials
{

class Mirror : public IMaterial
{
public:
  Mirror(float reflectivity = 1.0f, int shininess = 512);

  color_t shade(const LightingContext& ctx) const override;

  float reflectivity() const override;

private:
  float reflectivity_;
  int   shininess_;
};

}  // namespace materials
