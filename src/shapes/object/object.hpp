#pragma once

#include <vector>
#include "../AShape.hpp"
#include <libconfig.h++>
#include "../../BVH.hpp"

namespace shapes::object {

class Object: public AShape {
public:
    Object(const libconfig::Setting &cfg);
    ~Object() = default;

    std::optional<hitRecord::HitRecord> hit(raytracer::Ray &ray) const override;
    color_t getColor(const hitRecord::HitRecord &record) const override;

    void createBoundingBox() override;
private:
    std::vector<Vector3f> vertices_;
    std::vector<Vector3f> normals_;
    std::vector<std::shared_ptr<shapes::IShape>> faces_;
    std::shared_ptr<bvh::BVH> bvh_;

    void parseFile(std::string &file);
    Vector3f parseVertice(std::string &line);
    Vector3f parseNormal(std::string &line);
    void parseFace(std::string &line);

};

} // namespace shapes::object
