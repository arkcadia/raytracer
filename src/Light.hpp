#pragma once

#include <memory>
#include "Vector.hpp"
#include "shapes/IShape.hpp"
#include <libconfig.h++>

namespace light {

class Light {
    public:
      Light(const Vector3f &pos, float brightness = 1.0f);
      Light(shapes::IShape& shape);
      Light(std::shared_ptr<shapes::IShape>& shape);
      ~Light() = default;

      Vector3f getPosition() const { return position_; }
      float getBrightness() const { return brightness_; }
      color_t getColor() const {return color_;}
      void setColor(color_t color) { color_ = color; }

    private:
      std::shared_ptr<shapes::IShape> shape_;
      Vector3f position_;
      float brightness_ = 1.0f;
      color_t color_ = {255, 255, 255, 0};
};

} // namespace light
