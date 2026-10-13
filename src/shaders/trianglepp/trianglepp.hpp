#pragma once

#include "../AShader.hpp"
#include "../../commons.hpp"

namespace shaders::trianglepp {

class Trianglepp: public AShader {
public:
    Trianglepp() = default;
    ~Trianglepp() = default;

    void applyShaderLine(pixel_map &colors, pixel_map &output, int py);
    void applyShader(pixel_map &colors) override;
};

constexpr int samples = 2;
constexpr float fSamples = float(samples * samples * 2 * 2);

extern "C" {
    IShader *createShader(void);
    void destroyShader(IShader *);
}

} // namespace shaders::trianglepp
