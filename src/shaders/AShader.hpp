#pragma once

#include "IShader.hpp"

namespace shaders {

class AShader: public IShader {
public:
    void setStrength(int strength) { strength_ = strength; }
    void setThreads(int threads) { threads_ = threads; };
    int threads_;
    int strength_;
};

} // namespace shaders
