#include <cmath>
#include <thread>
#include <vector>
#include "blur.hpp"

namespace shaders::blur {

Blur::~Blur()
{

}

void Blur::applyShaderLine(std::vector<std::vector<color_t>> &colors, std::vector<std::vector<color_t>> &copy, int i)
{
    int radius = strength_ / 2;
    int kernel_size = 2 * radius + 1;
    int sample_count = kernel_size * kernel_size;

    for (size_t j = radius; j < colors[i].size() - radius; j++) {
        int total_r = 0, total_g = 0, total_b = 0;
        for (int di = -radius; di <= radius; di++) {
            for (int dj = -radius; dj <= radius; dj++) {
                total_r += colors[i + di][j + dj].r_;
                total_g += colors[i + di][j + dj].g_;
                total_b += colors[i + di][j + dj].b_;
            }
        }
        copy[i][j].r_ = total_r / sample_count;
        copy[i][j].g_ = total_g / sample_count;
        copy[i][j].b_ = total_b / sample_count;
    }

}

void Blur::applyShader(std::vector<std::vector<color_t>> &colors)
{
    std::vector<std::vector<color_t>> copy = colors;

    std::vector<std::thread> threadPool;
    int threads = threads_;

    int radius = strength_ / 2;
    int height = colors.size() - 2 * radius;
    int rowsPerThread = height / threads;

    for (int t = 0; t < threads; t++) {
        int startRow = radius + t * rowsPerThread;
        int endRow = (t == threads - 1)
            ? colors.size() - radius
            : startRow + rowsPerThread;

        threadPool.emplace_back([&colors, &copy, startRow, endRow, this]() {
            for (int i = startRow; i < endRow; i++)
                applyShaderLine(colors, copy, i);
        });
    }

    for (std::thread &t : threadPool)
        t.join();

    colors = copy;
}

extern "C" {
IShader *createShader(void)
{
    return new Blur();
}

void destroyShader(IShader *shader)
{
    delete shader;
}

}

} // namespace shaders::blur
