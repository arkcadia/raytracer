#include <algorithm>
#include <fstream>
#include <ios>
#include <iostream>
#include <memory>
#include <sstream>
#include "object.hpp"
#include "../../ShapeRegistry.hpp"
#include "../../commons.hpp"
#include "../triangle/triangle.hpp"

namespace shapes::object {

Object::Object(const libconfig::Setting &cfg)
{
    std::string file = cfg["file"];

    position_ = parsePosition(cfg);

    rotation_ = parseRotation(cfg);

    color_ = {255, 255, 255, 255};
    if (cfg.exists("color"))
        color_ = parseColor(cfg["color"]);

    parseFile(file);
}

Vector3f Object::parseVertice(std::string &line)
{
    Vector3f v;
    std::sscanf(line.c_str(), "v %f %f %f", &v.x_, &v.y_, &v.z_);
    return v;
}

Vector3f Object::parseNormal(std::string &line)
{
    Vector3f n;
    std::sscanf(line.c_str(), "vn %f %f %f", &n.x_, &n.y_, &n.z_);
    return n;
}

void Object::parseFace(std::string &line)
{
    std::vector<int> vIndices, nIndices;
    std::istringstream iss(line.substr(2));
    std::string token;

    while (iss >> token) {
        int vIdx = 0, vtIdx = 0, vnIdx = 0;

        // v//vn
        if (token.find("//") != std::string::npos) {
            std::sscanf(token.c_str(), "%d//%d", &vIdx, &vnIdx);
        // v/vt/vn
        } else if (std::count(token.begin(), token.end(), '/') == 2) {
            std::sscanf(token.c_str(), "%d/%d/%d", &vIdx, &vtIdx, &vnIdx);
        // v/vt
        } else if (token.find('/') != std::string::npos) {
            std::sscanf(token.c_str(), "%d/%d", &vIdx, &vtIdx);
        // v
        } else {
            std::sscanf(token.c_str(), "%d", &vIdx);
        }

        // indices start at 1
        vIndices.push_back(vIdx - 1);
        nIndices.push_back(vnIdx - 1);
    }

    for (size_t i = 1; i + 1 < vIndices.size(); i++) {
        int a = vIndices[0], b = vIndices[i], c = vIndices[i + 1];

        Vector3f normal(0, 0, 0);
        if (nIndices[0] >= 0 && nIndices[i] >= 0 && nIndices[i+1] >= 0) {
            normal = (normals_[nIndices[0]] + normals_[nIndices[i]] + normals_[nIndices[i+1]]) / 3.0f;
        }

        auto tri = std::make_shared<triangle::Triangle>(vertices_[a], vertices_[b], vertices_[c], normal);
        tri->createBoundingBox();
        tri->color_ = color_;
        faces_.push_back(tri);
    }
}

void Object::parseFile(std::string &file)
{
    std::ifstream in(file, std::ios_base::in);
    std::string tmp;

    while (std::getline(in, tmp)) {
        if (tmp.substr(0, 3) == "vn ")
            normals_.push_back(parseNormal(tmp));
        else if (tmp.substr(0, 2) == "v ") {
            Vector3f v = parseVertice(tmp);
            vertices_.push_back(v + position_);
        }
        else if (tmp.substr(0, 2) == "f ")
            parseFace(tmp);
    }

    std::cout << "[INFO] Loaded " << vertices_.size() << " vertices" << std::endl;
    std::cout << "[INFO] Loaded " << normals_.size() << " normals" << std::endl;
    std::cout << "[INFO] Loaded " << faces_.size() << " faces" << std::endl;
}

void Object::createBoundingBox()
{
    Vector3f bboxMin =  inf_vector;
    Vector3f bboxMax = -inf_vector;

    for (const auto& v : vertices_) {
        bboxMin.x_ = std::min(bboxMin.x_, v.x_);
        bboxMin.y_ = std::min(bboxMin.y_, v.y_);
        bboxMin.z_ = std::min(bboxMin.z_, v.z_);
        bboxMax.x_ = std::max(bboxMax.x_, v.x_);
        bboxMax.y_ = std::max(bboxMax.y_, v.y_);
        bboxMax.z_ = std::max(bboxMax.z_, v.z_);
    }

    bounding_box_ = aabb::AABB(bboxMin, bboxMax);

    if (!faces_.empty())
        bvh_ = std::make_shared<bvh::BVH>(faces_, 0, faces_.size());
}

std::optional<hitRecord::HitRecord> Object::hit(raytracer::Ray &ray) const
{
    if (!bvh_)
        return std::nullopt;

    auto result = bvh_->willIntersect(ray);
    if (!result)
        return std::nullopt;

    result->record.data_ = result->shape.get();
    return result->record;
}

color_t Object::getColor(const hitRecord::HitRecord &rec) const
{
    if (rec.data_) {
        auto *face = static_cast<shapes::IShape *>(rec.data_);
        return face->getColor(rec);
    }
    return color_;
}

extern "C" void registerPlugin() {
    ShapeRegistry::instance().registerShape("object",
        [](const libconfig::Setting &cfg) {
            return std::make_shared<Object>(cfg);
        }
    );
}

} // namespace shapes::object
