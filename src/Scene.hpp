#pragma once

#include <filesystem>
#include <functional>
#include <optional>
#include <unordered_map>
#include <vector>
#include <memory>
#include "BVH.hpp"
#include "Camera.hpp"
#include "Color.hpp"
#include "DLLoader.hpp"
#include "Ray.hpp"
#include <libconfig.h++>
#include "Light.hpp"
#include "display/draw.hpp"
#include "shapes/IShape.hpp"

namespace raytracer {

class Scene {
    static const float SHADOW_BIAS;

public:
    Scene();
    ~Scene();

    void parsePrimitives(const libconfig::Setting &);
    void parseLights(const libconfig::Setting &);

    void renderScene();

    void applyShaders();
    void addShader(std::string name, int strength);

    void writeImagePPM();

    camera::Camera camera_;

    std::string config_file_;
    std::string output_file_ = "";
    int threads_ = 1;
    bool gui_ = false;
    int rebounds_ = 50;

    color_t sky_color_ = {0, 0, 0, 255};

private:
    void runPass();
    void renderLine(int row);
    color_t renderPixel(int x, int y);
    color_t renderLight(int x, int y);

    bool isInShadow(const Vector3f &origin, const Vector3f &to_light, float dist) const;
    color_t applyLighting(const shapes::HitResult &hit) const;
    color_t applyLightingWithReflection(Ray &ray, const shapes::HitResult &hit, int depth) const;
    void loadPlugins();
    void applyGlow();

    void loadShapePlugins(const std::filesystem::directory_entry &file);
    void loadShaderPlugins(const std::filesystem::directory_entry &file);

    std::vector<std::shared_ptr<shapes::IShape>> primitives_;
    std::vector<std::shared_ptr<light::Light>> lights_;
    std::shared_ptr<bvh::BVH> bvh_;

    pixel_map pixel_colors_;
    std::vector<shapes::HitResult>   hit_pool_;
    std::vector<shapes::HitResult *> hit_cache_;

    std::unordered_map<std::string, DLLoader> shapes_libs_;
    std::unordered_map<std::string, DLLoader> shaders_libs_;

    std::unordered_map<std::string, int> active_shaders_;

    std::unique_ptr<RenderBuffer> render_buf_;

    float ambient_multiplier_ = 1;
    float diffuse_multiplier_ = 1;
};

} //namespace raytracer
