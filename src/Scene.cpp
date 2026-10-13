#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <thread>
#include <unordered_map>
#include <vector>
#include "Scene.hpp"
#include <dlfcn.h>
#include "BVH.hpp"
#include "Color.hpp"
#include "DLLoader.hpp"
#include "commons.hpp"
#include "display/draw.hpp"
#include "shaders/IShader.hpp"
#include "shapes/IShape.hpp"
#include "ShapeRegistry.hpp"
#include "Light.hpp"

namespace raytracer {

Scene::Scene()
{
    loadPlugins();
}

Scene::~Scene()
{
    hit_cache_.clear();
    hit_pool_.clear();
    bvh_->clear();
    primitives_.clear();
    lights_.clear();
    ShapeRegistry::instance().clear();
}

void Scene::loadShapePlugins(const std::filesystem::directory_entry &file)
{
    std::string name = file.path().filename().replace_extension("");

    if (name.compare(0, 9, "libshapes"))
        return;

    std::string module = name.substr(name.find("_") + 1);

    shapes_libs_[module] = DLLoader(file.path(), RTLD_NOW | RTLD_GLOBAL);

    try {
        void (*registerPlugin)() = shapes_libs_[module].sym<void (*)()>("registerPlugin");
        registerPlugin();
    } catch (...) {
        std::clog << "[WARNING] Plugin \"" + module + "\" missing \"registerPlugin\" function" << std::endl;
    }
}

void Scene::loadShaderPlugins(const std::filesystem::directory_entry &file)
{
    std::string name = file.path().filename().replace_extension("");

    if (name.compare(0, 10, "libshaders"))
        return;

    std::string module = name.substr(name.find("_") + 1);

    shaders_libs_[module] = DLLoader(file.path(), RTLD_LAZY | RTLD_GLOBAL);
}

void Scene::loadPlugins()
{
    std::filesystem::directory_entry entry("plugins/libshapes_triangle.so");
    loadShapePlugins(entry);

    for (const auto &file:std::filesystem::directory_iterator("plugins/")) {
        loadShapePlugins(file);
        loadShaderPlugins(file);
    }
}

void Scene::parsePrimitives(const libconfig::Setting &primitives)
{
    std::unordered_map<std::string, std::string> sections;

    for (const auto &module:shapes_libs_) {
        std::string name = module.first;
        std::string key = name + "s";
        sections[key] = name;
    }

    for (auto &[key, type]:sections) {
        if (!primitives.exists(key))
            continue;

        const libconfig::Setting &group = primitives[key.c_str()];

        for (int i = 0; i < group.getLength(); i++) {
            std::shared_ptr<shapes::IShape> shape = ShapeRegistry::instance().create(type, group[i]);
            if (shape) {
                if (group[i].exists("material")) {
                    auto mat = parseMaterial(group[i]["material"]);
                    if (mat)
                        shape->setMaterial(mat);
                }
                shape->createBoundingBox();
                primitives_.push_back(shape);
            }
        }
    }

    if (!primitives_.empty())
        bvh_ = std::make_shared<bvh::BVH>(primitives_, 0, primitives_.size());
}

color_t Scene::renderPixel(int x, int y)
{
    Vector3f pixel_center =
        camera_.pixel00_loc_ +
        (x * camera_.pixel_delta_u_) +
        (y * camera_.pixel_delta_v_);
    Ray r(camera_.center_, pixel_center - camera_.center_);

    std::optional<shapes::HitResult> result = bvh_->willIntersect(r);

    if (!result) {
        hit_cache_[y * camera_.image_width_ + x] = nullptr;
        return sky_color_;
    }
    shapes::HitResult *slot = &hit_pool_[y * camera_.image_width_ + x];
    *slot = std::move(*result);
    hit_cache_[y * camera_.image_width_ + x] = slot;
    return slot->shape->getColor(slot->record);
}

void Scene::renderLine(int row)
{
    bool overwrite = !pixel_colors_[row].empty();
    for (int col = 0; col < camera_.image_width_; col++) {
        color_t color = renderPixel(col, row);
        if (overwrite) {
          pixel_colors_[row][col] = color;
        } else
          pixel_colors_[row].push_back(color);
        color = renderLight(col, row);
          pixel_colors_[row][col] = color;
    }

    if (!gui_)
        return;

    render_buf_->colors[row] = pixel_colors_[row];
    render_buf_->row_ready[row].store(true, std::memory_order_release);
}

void Scene::runPass()
{
    int height = camera_.image_height_;
    std::vector<std::thread> pool;
    for (int t = 0; t < threads_; t++) {
        pool.emplace_back([this, t, height]() {
            for (int i = t; i < height; i += threads_)
                renderLine(i);
        });
    }
    for (std::thread &th : pool)
        th.join();
}

void Scene::renderScene()
{
    int height = camera_.image_height_;
    int width  = camera_.image_width_;

    pixel_colors_.resize(height);
    hit_pool_.resize(width * height);
    hit_cache_.assign(width * height, nullptr);
    render_buf_ = std::make_unique<RenderBuffer>(width, height);

    std::thread display_thread;
    if (gui_)
        display_thread = std::thread([this]() { draw_sfml_live(*render_buf_); });

    runPass();
    applyGlow();
    applyShaders();
    writeImagePPM();

    if (!gui_)
        return;

    render_buf_->colors = pixel_colors_;
    render_buf_->shaders_done.store(true, std::memory_order_release);
    display_thread.join();
}

void Scene::addShader(std::string name, int strength)
{
    if (shaders_libs_.find(name) == shaders_libs_.end()) {
        std::clog << "[WARNING] Shader " + name + " not found" << std::endl;
        return;
    }
    active_shaders_[name] = strength;
}

void Scene::applyShaders()
{
    for (const auto &active:active_shaders_) {
        shaders::IShader *obj = shaders_libs_[active.first].sym<shaders::IShader *(*)()>("createShader")();
        obj->setStrength(active.second);
        obj->setThreads(threads_);
        obj->applyShader(pixel_colors_);
        shaders_libs_[active.first].sym<void (*)(shaders::IShader *)>("destroyShader")(obj);
    }
}

void Scene::writeImagePPM()
{
    if (output_file_ == "")
        return;

    std::ofstream fout(output_file_);
    if (!fout.is_open())
        std::cerr << "Couldn't open file: " << output_file_ << std::endl;

    fout << "P3\n" << camera_.image_width_ << ' ' << camera_.image_height_ << "\n255\n";

    for (const auto &line: pixel_colors_)
        for (const auto &color: line)
            fout << (int)color.r_ << " " << (int)color.g_ << " " << (int)color.b_ << "\n";
}

} // namespace raytracer
