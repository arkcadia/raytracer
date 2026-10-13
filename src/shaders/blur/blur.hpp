#pragma once

#include "../AShader.hpp"

namespace shaders::blur {

class Blur: public AShader {
public:
    Blur(int strength = 1, int threads = 1) {strength_ = strength; threads_ = threads; };
    ~Blur() override;

    void applyShader(std::vector<std::vector<color_t>> &colors) override;
    void applyShaderLine(std::vector<std::vector<color_t>> &colors, std::vector<std::vector<color_t>> &copy, int line);
};

extern "C" {
    IShader *createShader(void);
    void destroyShader(IShader *);
}

} // namespace shaders::blur
