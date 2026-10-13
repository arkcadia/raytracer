#include "commons.hpp"
#include <libconfig.h++>
#include "Vector.hpp"
#include "materials/matte/matte.hpp"
#include "materials/metal/metal.hpp"
#include "materials/mirror/mirror.hpp"
#include "materials/plastic/plastic.hpp"
#include "materials/water/water.hpp"

color_t parseColor(const libconfig::Setting &cfg)
{
    uint8_t r = 0, g = 0, b = 0, a = 255;

    if (cfg.exists("color")) {
        const libconfig::Setting &color = cfg["color"];

        if (color.exists("r"))
            r = (int)color["r"];
        if (color.exists("g"))
            g = (int)color["g"];
        if (color.exists("b"))
            b = (int)color["b"];
        if (color.exists("a"))
            a = (int)color["a"];

        return {r, g, b, a};
    }

    if (cfg.exists("r"))
        r = (int)cfg["r"];
    if (cfg.exists("g"))
        g = (int)cfg["g"];
    if (cfg.exists("b"))
        b = (int)cfg["b"];
    if (cfg.exists("a"))
        a = (int)cfg["a"];

    return {r, g, b, a};
}

Vector3f parsePosition(const libconfig::Setting &cfg)
{
    Vector3f pos = {};

    try { pos.x_ = (int)cfg["x"]; }
    catch (...) { pos.x_ = cfg.lookup("x"); }
    try { pos.y_ = (int)cfg["y"]; }
    catch (...) { pos.y_ = cfg.lookup("y"); }
    try { pos.z_ = (int)cfg["z"]; }
    catch (...) { pos.z_ = cfg.lookup("z"); }

    return pos;
}

Vector3f parseRotation(const libconfig::Setting &cfg)
{
    Vector3f pos = {};

    const libconfig::Setting &rotation = cfg;
    try { const libconfig::Setting &rotation = cfg["rotation"]; }
    catch (...) { return pos; }

    try { pos.x_ = (int)rotation["x"]; }
    catch (...) { pos.x_ = rotation.lookup("x"); }
    try { pos.y_ = (int)rotation["y"]; }
    catch (...) { pos.y_ = rotation.lookup("y"); }
    try { pos.z_ = (int)rotation["z"]; }
    catch (...) { pos.z_ = rotation.lookup("z"); }

    return pos;
}

std::shared_ptr<materials::IMaterial> parseMaterial(const libconfig::Setting &cfg)
{
    std::string type;
    cfg.lookupValue("type", type);

    if (type == "plastic") {
        float diff = 0.8f, spec = 0.5f;
        int shine = 64;
        cfg.lookupValue("diffuse", diff);
        cfg.lookupValue("specular", spec);
        cfg.lookupValue("shininess", shine);
        return std::make_shared<materials::Plastic>(diff, spec, shine);
    }
    if (type == "mirror") {
        float refl = 1.0f;
        int shine = 512;
        cfg.lookupValue("reflectivity", refl);
        cfg.lookupValue("shininess", shine);
        return std::make_shared<materials::Mirror>(refl, shine);
    }
    if (type == "matte") {
        float roughness = 0.8f;
        cfg.lookupValue("roughness", roughness);
        return std::make_shared<materials::matte>(roughness);
    }
    if (type == "metal") {
        float roughness = 0.2f, metallic = 0.8f;
        cfg.lookupValue("roughness", roughness);
        cfg.lookupValue("metallic", metallic);
        return std::make_shared<materials::metal>(roughness, metallic);
    }
    if (type == "water") {
        color_t depth_color = {50, 150, 200, 255};
        float transparency = 0.7f, wave_intensity = 0.3f;
        if (cfg.exists("depth_color"))
            depth_color = parseColor(cfg["depth_color"]);
        cfg.lookupValue("transparency", transparency);
        cfg.lookupValue("wave_intensity", wave_intensity);
        return std::make_shared<materials::water>(depth_color, transparency, wave_intensity);
    }
    return nullptr;
}
