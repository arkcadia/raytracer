#pragma once

#include "../AShader.hpp"

namespace shaders::mexican {

class Mexican: public AShader {
public:
    Mexican(int strength = 1, int threads = 1) {strength_ = strength; threads_ = threads; };
    ~Mexican() override;

    void applyShader(std::vector<std::vector<color_t>> &colors) override;
    void applyShaderLine(std::vector<color_t> &line);
};

extern "C" {
    IShader *createShader(void);
    void destroyShader(IShader *);
}

} // namespace shaders::mexican
