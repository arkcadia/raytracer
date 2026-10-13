#ifndef MOBIUS_HPP_
#define MOBIUS_HPP_

#include "../AShape.hpp"
#include "../triangle/triangle.hpp"
#include <vector>
#include <memory>

namespace shapes::mobius {

class Mobius : public AShape {
public:

    Mobius(const libconfig::Setting& cfg);
    ~Mobius() override = default;

    std::optional<hitRecord::HitRecord> hit(raytracer::Ray& ray) const override;

    color_t getColor(const hitRecord::HitRecord& rec) const override;

    void createBoundingBox() override;

private:

    void generateMesh(int steps_u, int steps_v);

    float R_;
    float w_;
    color_t color_;

    std::vector<std::shared_ptr<shapes::triangle::Triangle>> triangles_;
};

} // namespace shapes::mobius

#endif