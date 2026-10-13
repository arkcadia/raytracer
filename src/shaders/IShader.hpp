#pragma once

#include "../Color.hpp"
#include "vector"

namespace shaders {

class IShader {
public:
    virtual ~IShader() = 0;
    virtual void applyShader(std::vector<std::vector<color_t>> &colors) = 0;
    virtual void setStrength(int strength) = 0;
    virtual void setThreads(int threads) = 0;
};

IShader::~IShader() {}

} // namespace shaders
