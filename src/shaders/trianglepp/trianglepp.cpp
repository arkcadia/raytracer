/* * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                        *
* This shader is originally from hiroakioishi on github  *
* Code has been adapted for use in this project          *
* Source:                                                *
*   - https://github.com/hiroakioishi/UnityImageEffects  *
*                                                        *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <thread>
#include "trianglepp.hpp"
#include "../../Vector.hpp"

namespace shaders::trianglepp {

Vector3f SRGBToLinear(Vector3f sRGBCol)
{
	Vector3f linearRGBLo = sRGBCol / 12.92;
	Vector3f linearRGBHi = pow( ( sRGBCol + 0.055 ) / 1.055, Vector3f(2.4, 2.4, 2.4) );
	Vector3f linearRGB = sRGBCol <= Vector3f(0.04045, 0.04045, 0.04045) ? linearRGBLo : linearRGBHi;

	return linearRGB;
}

Vector3f linearToSRGB(Vector3f linearCol)
{
	Vector3f sRGBLo = linearCol * 12.92;
	Vector3f sRGBHi = (pow(abs(linearCol), Vector3f(1.0 / 2.4, 1.0 / 2.4, 1.0 / 2.4)) * 1.055) - 0.055;
	Vector3f sRGB   = linearCol <= Vector3f(0.0031308, 0.0031308, 0.0031308) ? sRGBLo : sRGBHi;

	return sRGB;
}

static inline float step(float edge, float val) {
    return val >= edge ? 1.0f : 0.0f;
}

static inline Vector3f sampleTex(const pixel_map &colors, float uvx, float uvy)
{
    int width  = (int)colors.size();
    int height = (int)colors[0].size();
    int px = std::clamp((int)(uvx * width),  0, width  - 1);
    int py = std::clamp((int)(uvy * height), 0, height - 1);
    color_t c = colors[px][py];

    return Vector3f(c.r_ / 255.0f, c.g_ / 255.0f, c.b_ / 255.0f);
}

void Trianglepp::applyShaderLine(pixel_map &colors, pixel_map &output, int py)
{
    const float scale = 25.0f * (strength_ / 10.0);
    const int width  = (int)colors.size();
    const int height = (int)colors[0].size();
    const float aspectRatio = (float)width / (float)height;

    for (int px = 0; px < width; px++) {
        float uvx = (float)px / (float)width  * aspectRatio;
        float uvy = (float)py / (float)height;

        float mosaic_u = std::floor(uvx * scale) / scale;
        float mosaic_v = std::floor(uvy * scale) / scale;

        float cell_x = (uvx - mosaic_u) * scale;
        float cell_y = (uvy - mosaic_v) * scale;

        float triOffset_x = step(1.0f - cell_y, cell_x) / (2.0f * scale);
        float triOffset_y = step(      cell_x,  cell_y) / (2.0f * scale);

        float sampleUVx = (mosaic_u + triOffset_x) / aspectRatio;
        float sampleUVy =  mosaic_v + triOffset_y;

        Vector3f sample(0, 0, 0);
        for (int x = -samples; x < samples; x++) {
            for (int y = -samples; y < samples; y++) {
                float subUVx = sampleUVx + (aspectRatio / (scale * fSamples)) * float(samples + x);
                float subUVy = sampleUVy + (1.0f       / (scale * fSamples)) * float(samples + y);
                sample += SRGBToLinear(sampleTex(colors, subUVx, subUVy));
            }
        }

        sample /= fSamples;
        Vector3f pre_color = linearToSRGB(sample);
        output[px][py].r_ = pre_color.x_ * 255;
        output[px][py].g_ = pre_color.y_ * 255;
        output[px][py].b_ = pre_color.z_ * 255;
    }
}

void Trianglepp::applyShader(pixel_map &colors)
{
    std::vector<std::thread> threadPool;
    int threads = threads_;

    int height = (int)colors[0].size();
    int rowsPerThread = height / threads;

    pixel_map output = colors;

    for (int t = 0; t < threads; t++) {
        int startRow = t * rowsPerThread;
        int endRow = (t == threads - 1) ? height : startRow + rowsPerThread;
        threadPool.emplace_back([&colors, &output, startRow, endRow, this]() {
            for (int py = startRow; py < endRow; py++)
                applyShaderLine(colors, output, py);
        });
    }

    for (std::thread &t : threadPool)
        t.join();

    colors = std::move(output);
}

extern "C" {
IShader *createShader(void)
{
    return new Trianglepp();
}

void destroyShader(IShader *shader)
{
    delete shader;
}

}

} // namespace shaders::trianglepp
