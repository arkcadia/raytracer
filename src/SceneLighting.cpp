#include <cmath>
#include <limits>
#include <optional>
#include <vector>
#include "Scene.hpp"
#include "Ray.hpp"
#include "Vector.hpp"
#include "Light.hpp"
#include "commons.hpp"
#include "ShapeRegistry.hpp"
#include "shapes/IShape.hpp"

const float raytracer::Scene::SHADOW_BIAS = 1e-3f;

namespace raytracer {

void Scene::parseLights(const libconfig::Setting &lights)
{
    lights.lookupValue("ambient", ambient_multiplier_);
    lights.lookupValue("diffuse", diffuse_multiplier_);
    std::string key = lights.exists("points") ? "points" : "point";
    const libconfig::Setting& pointList = lights[key.c_str()];

    for (int i = 0; i < pointList.getLength(); i++) {
        const libconfig::Setting& entry = pointList[i];
        std::shared_ptr<shapes::IShape> shape = nullptr;
        if (entry.exists("shape")) {

            const libconfig::Setting& shapeCfg = entry["shape"];
            std::string type;

            if (shapeCfg.lookupValue("type", type))
                shape = ShapeRegistry::instance().create(type, shapeCfg);

        } else if (entry.exists("x")) {
            double dx = 0, dy = 0, dz = 0;
            double brightness = 1.0;

            if (!entry.lookupValue("x", dx)) { int i; entry.lookupValue("x", i); dx = (double)i; }
            if (!entry.lookupValue("y", dy)) { int i; entry.lookupValue("y", i); dy = (double)i; }
            if (!entry.lookupValue("z", dz)) { int i; entry.lookupValue("z", i); dz = (double)i; }

            entry.lookupValue("brightness", brightness);

            std::shared_ptr<light::Light> new_light = std::make_shared<light::Light>(
                Vector3f((float)dx, (float)dy, (float)dz),
                (float)brightness
            );

            if (entry.exists("color"))
                new_light->setColor(parseColor(entry["color"]));

            lights_.push_back(new_light);

            bool show_source = false;
            entry.lookupValue("source", show_source);
            if (show_source) {
                libconfig::Config tmp;
                libconfig::Setting &s = tmp.getRoot();
                s.add("x", libconfig::Setting::TypeInt) = (int)dx;
                s.add("y", libconfig::Setting::TypeInt) = (int)dy;
                s.add("z", libconfig::Setting::TypeInt) = (int)dz;
                s.add("r", libconfig::Setting::TypeFloat) = 0.3f;
                s.add("emissive", libconfig::Setting::TypeBoolean) = true;
                libconfig::Setting &col = s.add("color", libconfig::Setting::TypeGroup);
                color_t lc = new_light->getColor();
                col.add("r", libconfig::Setting::TypeInt) = (int)lc.r_;
                col.add("g", libconfig::Setting::TypeInt) = (int)lc.g_;
                col.add("b", libconfig::Setting::TypeInt) = (int)lc.b_;
                std::shared_ptr<shapes::IShape> source = ShapeRegistry::instance().create("sphere", s);
                if (source) {
                    source->createBoundingBox();
                    primitives_.push_back(source);
                }
            }
        }

        if (shape) {
            std::shared_ptr<light::Light> new_light = std::make_shared<light::Light>(shape);
            if (entry.exists("color"))
                new_light->setColor(parseColor(entry["color"]));
            lights_.push_back(new_light);
        }
    }

    if (lights.exists("sky"))
        sky_color_ = parseColor(lights["sky"]);
}

bool Scene::isInShadow(const Vector3f &origin, const Vector3f &to_light, float dist) const
{
    Ray shadow_ray(origin, to_light);
    std::optional<shapes::HitResult> result = bvh_->willIntersect(shadow_ray, dist);
    if (!result)
        return false;
    if (result->shape->isEmissive())
        return false;
    return result->record.t_ < dist - 1e-3f;
}

color_t Scene::applyLighting(const shapes::HitResult &hit) const
{
    color_t base = hit.shape->getColor(hit.record);
    Vector3f normal = hit.record.normal_;
    std::shared_ptr<materials::IMaterial> mat = hit.shape->getMaterial();

    Vector3f shadow_origin = hit.record.point_ + SHADOW_BIAS * normal;

    float r = base.r_ * ambient_multiplier_;
    float g = base.g_ * ambient_multiplier_;
    float b = base.b_ * ambient_multiplier_;

    Vector3f to_camera = unit_vector(camera_.center_ - hit.record.point_);

    for (const auto &light : lights_) {
        Vector3f to_light_raw = light->getPosition() - hit.record.point_;
        float dist = (float)to_light_raw.length();
        Vector3f dir = to_light_raw / dist;

        if (isInShadow(shadow_origin, dir, dist))
            continue;

        if (mat) {
            materials::LightingContext ctx{
                normal, dir, to_camera,
                base, light->getColor(),
                light->getBrightness() * diffuse_multiplier_
            };
            color_t shaded = mat->shade(ctx);
            r += shaded.r_;
            g += shaded.g_;
            b += shaded.b_;
        } else {
            float diffuse   = std::max(0.0f, (float)dot(normal, dir));
            float intensity = light->getBrightness() * diffuse * diffuse_multiplier_;
            color_t color   = light->getColor();

            r += base.r_ * (color.r_ / 255.0f) * intensity;
            g += base.g_ * (color.g_ / 255.0f) * intensity;
            b += base.b_ * (color.b_ / 255.0f) * intensity;
        }
    }

    return {
        static_cast<uint8_t>(std::min(255.0f, r)),
        static_cast<uint8_t>(std::min(255.0f, g)),
        static_cast<uint8_t>(std::min(255.0f, b)),
        255
    };
}

color_t Scene::applyLightingWithReflection(Ray &ray, const shapes::HitResult &hit, int depth) const
{
    color_t local = applyLighting(hit);

    std::shared_ptr<materials::IMaterial> mat = hit.shape->getMaterial();
    if (!mat || mat->reflectivity() <= 0.0f || depth <= 0)
        return local;

    Vector3f normal   = hit.record.normal_;
    Vector3f incident = unit_vector(ray.direction());
    Vector3f reflected_dir = incident - 2.0f * (float)dot(incident, normal) * normal;

    Ray reflected_ray(hit.record.point_ + SHADOW_BIAS * normal, reflected_dir);

    std::optional<shapes::HitResult> reflected_hit = bvh_->willIntersect(reflected_ray);
    color_t reflected = reflected_hit
        ? applyLightingWithReflection(reflected_ray, *reflected_hit, depth - 1)
        : sky_color_;

    float r_factor = mat->reflectivity();
    float l_factor = 1.0f - r_factor;
    return {
        static_cast<uint8_t>(std::min(255.0f, l_factor * (float)local.r_ + r_factor * (float)reflected.r_)),
        static_cast<uint8_t>(std::min(255.0f, l_factor * (float)local.g_ + r_factor * (float)reflected.g_)),
        static_cast<uint8_t>(std::min(255.0f, l_factor * (float)local.b_ + r_factor * (float)reflected.b_)),
        255
    };
}

color_t Scene::renderLight(int x, int y)
{
    shapes::HitResult *hit = hit_cache_[y * camera_.image_width_ + x];

    if (!hit)
        return pixel_colors_[y][x];

    if (hit->shape->isEmissive())
        return pixel_colors_[y][x];

    Vector3f pixel_center =
        camera_.pixel00_loc_ +
        (x * camera_.pixel_delta_u_) +
        (y * camera_.pixel_delta_v_);
    Ray r(camera_.center_, pixel_center - camera_.center_);

    return applyLightingWithReflection(r, *hit, rebounds_);
}

void Scene::applyGlow()
{
    int height = camera_.image_height_;
    int width  = camera_.image_width_;
    constexpr int radius = 40;
    constexpr float sigma = radius / 3.0f;

    std::vector<float> gr(width * height, 0.f);
    std::vector<float> gg(width * height, 0.f);
    std::vector<float> gb(width * height, 0.f);

    for (int ey = 0; ey < height; ey++) {
        for (int ex = 0; ex < width; ex++) {
            shapes::HitResult *hit = hit_cache_[ey * width + ex];
            if (!hit || !hit->shape->isEmissive())
                continue;

            color_t ec = pixel_colors_[ey][ex];

            for (int dy = -radius; dy <= radius; dy++) {
                for (int dx = -radius; dx <= radius; dx++) {
                    int nx = ex + dx;
                    int ny = ey + dy;
                    if (nx < 0 || nx >= width || ny < 0 || ny >= height)
                        continue;
                    float dist = std::sqrt((float)(dx * dx + dy * dy));
                    if (dist > radius)
                        continue;
                    float t = std::exp(-(dist * dist) / (2.f * sigma * sigma));
                    int idx = ny * width + nx;
                    gr[idx] = std::max(gr[idx], ec.r_ * t);
                    gg[idx] = std::max(gg[idx], ec.g_ * t);
                    gb[idx] = std::max(gb[idx], ec.b_ * t);
                }
            }
        }
    }

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            shapes::HitResult *hit = hit_cache_[y * width + x];
            if (hit && hit->shape->isEmissive())
                continue;
            int idx = y * width + x;
            color_t &p = pixel_colors_[y][x];
            p.r_ = (uint8_t)std::max((float)p.r_, gr[idx]);
            p.g_ = (uint8_t)std::max((float)p.g_, gg[idx]);
            p.b_ = (uint8_t)std::max((float)p.b_, gb[idx]);
        }
    }
}

} // namespace raytracer
