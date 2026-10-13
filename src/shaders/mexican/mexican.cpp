#include <algorithm>
#include <cmath>
#include <thread>
#include "../../Color.hpp"
#include <vector>
#include "mexican.hpp"

namespace shaders::mexican {

Mexican::~Mexican()
{

}

static inline void applyMexicanPixel(color_t &px, float intensity)
{
    float r = std::min(255.0f, px.r_ * 1.18f + 15);
    float g = std::min(255.0f, px.g_ * 1.06f + 5);
    float b = std::max(0.0f, px.b_ * 0.72f - 10);

    float lum = 0.299 * r + 0.587 * g + 0.114 * b;
    float saturation = 0.85;

    r = lum + (r - lum) * saturation;
    g = lum + (g - lum) * saturation;
    b = lum + (b - lum) * saturation;

    r = std::min(255.0f, std::max(0.0f, px.r_ + (r - px.r_) * intensity));
    g = std::min(255.0f, std::max(0.0f, px.g_ + (g - px.g_) * intensity));
    b = std::min(255.0f, std::max(0.0f, px.b_ + (b - px.b_) * intensity));

    px.r_ = r;
    px.g_ = g;
    px.b_ = b;
}

void Mexican::applyShaderLine(std::vector<color_t> &line)
{
    int width  = static_cast<int>(line.size());
    float intensity = std::min(strength_, 100) / 100.0;

    for (int j = 0; j < width; j++) {
        applyMexicanPixel(line[j], intensity);
    }
}

void Mexican::applyShader(std::vector<std::vector<color_t>> &colors)
{
    std::vector<std::thread> threadPool;
    int threads = threads_;
    int rowsPerThread = colors.size() / threads;

    for (int t = 0; t < threads; t++) {
        int startRow = t * rowsPerThread;
        int endRow = (t == threads - 1)
            ? colors.size()
            : startRow + rowsPerThread;
        threadPool.emplace_back([&colors, startRow, endRow, this]() {
            for (int i = startRow; i < endRow; i++)
                applyShaderLine(colors[i]);
        });
    }
    for (std::thread &t : threadPool)
        t.join();
}

extern "C" {
IShader *createShader(void)
{
    return new Mexican();
}

void destroyShader(IShader *shader)
{
    delete shader;
}

}

} // namespace shaders::mexican
