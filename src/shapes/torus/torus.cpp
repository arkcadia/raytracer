#include "torus.hpp"
#include "../../ShapeRegistry.hpp"
#include "../../commons.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace shapes::torus {

static double evaluateTorusFunction(double px, double py, double pz, double R, double r)
{
    double p2 = px*px + py*py + pz*pz;
    double h = p2 + R*R - r*r;
    return h*h - 4.0*R*R*(px*px + pz*pz);
}

static double evaluateTorusDerivativeAlongRay(double px, double py, double pz,
    double Dx, double Dy, double Dz, double R, double r)
{
    double p2 = px*px + py*py + pz*pz;
    double h = p2 + R*R - r*r;
    return 4.0*h*(px*Dx + py*Dy + pz*Dz) - 8.0*R*R*(px*Dx + pz*Dz);
}

static std::vector<long double> solveCubic(long double A, long double B, long double C)
{
    constexpr long double PI = 3.14159265358979323846264338327950288L;
    long double p = B - A * A / 3.0L;
    long double q = 2.0L * A * A * A / 27.0L - A * B / 3.0L + C;

    long double D = q * q / 4.0L + p * p * p / 27.0L;
    long double offset = -A / 3.0L;
    std::vector<long double> roots;

    if (D > 1e-18L) {
        long double sqD = std::sqrt(D);
        roots.push_back(std::cbrt(-q / 2.0L + sqD) + std::cbrt(-q / 2.0L - sqD) + offset);
    } else if (D >= -1e-18L) {
        long double u = std::cbrt(-q / 2.0L);
        roots.push_back(2.0L * u + offset);
        roots.push_back(-u + offset);
    } else {
        long double r_val = std::sqrt(-p * p * p / 27.0L);
        long double phi = std::acos(std::clamp(-q / (2.0L * r_val), -1.0L, 1.0L));
        long double m = 2.0L * std::cbrt(r_val);
        roots.push_back(m * std::cos(phi / 3.0L) + offset);
        roots.push_back(m * std::cos((phi + 2.0L * PI) / 3.0L) + offset);
        roots.push_back(m * std::cos((phi + 4.0L * PI) / 3.0L) + offset);
    }
    return roots;
}

static std::vector<double> solveQuartic(long double a, long double b, long double c, long double d)
{
    long double p = b - 3.0L * a * a / 8.0L;
    long double q = a * a * a / 8.0L - a * b / 2.0L + c;
    long double r = -3.0L * a * a * a * a / 256.0L + a * a * b / 16.0L - a * c / 4.0L + d;
    long double shift = a / 4.0L;
    std::vector<double> result;

    if (std::abs(q) < 1e-14L) {
        long double disc = p * p - 4.0L * r;
        if (disc >= -1e-14L) {
            long double sq = std::sqrt(std::max(0.0L, disc));
            long double u_sq[2] = {(-p + sq) / 2.0L, (-p - sq) / 2.0L};
            for (long double usq : u_sq) {
                if (usq >= -1e-14L) {
                    long double u = std::sqrt(std::max(0.0L, usq));
                    result.push_back((double)(u - shift));
                    result.push_back((double)(-u - shift));
                }
            }
        }
        return result;
    }

    auto ys = solveCubic(p, p * p / 4.0L - r, -q * q / 8.0L);
    long double y = *std::max_element(ys.begin(), ys.end());

    if (y < 0.0L) return result;

    long double S = std::sqrt(2.0L * y) / 2.0L;
    if (S < 1e-14L) return result;

    long double common = -y / 2.0L - p / 2.0L;
    long double q4S = q / (4.0L * S);

    long double disc1 = common - q4S;
    long double disc2 = common + q4S;

    if (disc1 >= -1e-14L) {
        long double sq1 = std::sqrt(std::max(0.0L, disc1));
        result.push_back((double)(S + sq1 - shift));
        result.push_back((double)(S - sq1 - shift));
    }
    if (disc2 >= -1e-14L) {
        long double sq2 = std::sqrt(std::max(0.0L, disc2));
        result.push_back((double)(-S + sq2 - shift));
        result.push_back((double)(-S - sq2 - shift));
    }
    return result;
}

Torus::Torus(const libconfig::Setting& cfg)
{
    position_ = parsePosition(cfg);

    rotation_ = parseRotation(cfg);

    major_radius_ = 5.0f;
    if (!cfg.lookupValue("R", major_radius_)) {
        int iR = 5;
        cfg.lookupValue("R", iR);
        major_radius_ = (float)iR;
    }
    minor_radius_ = 2.0f;
    if (!cfg.lookupValue("r", minor_radius_)) {
        int ir = 2;
        cfg.lookupValue("r", ir);
        minor_radius_ = (float)ir;
    }
    color_ = parseColor(cfg["color"]);
}

void Torus::createBoundingBox()
{
    float outer = major_radius_ + minor_radius_;
    bounding_box_ = aabb::AABB(
        position_ - Vector3f(outer, outer, outer),
        position_ + Vector3f(outer, outer, outer));
}

std::optional<hitRecord::HitRecord> Torus::hit(raytracer::Ray& ray) const
{
    const double epsilon = 1e-4;

    Vector3f O_loc = inverseRotateVector(ray.origin() - position_, rotation_);
    Vector3f D_loc = inverseRotateVector(ray.direction(), rotation_);

    long double Ox = O_loc.x_, Oy = O_loc.y_, Oz = O_loc.z_;
    long double Dx = D_loc.x_, Dy = D_loc.y_, Dz = D_loc.z_;
    long double R = major_radius_;
    long double r = minor_radius_;

    long double G = 4.0L * R * R;
    long double H = Ox*Ox + Oy*Oy + Oz*Oz + R*R - r*r;
    long double I = Ox*Dx + Oy*Dy + Oz*Dz;
    long double J = Dx*Dx + Dy*Dy + Dz*Dz;

    long double c4 = J * J;
    long double c3 = 4.0L * J * I;
    long double c2 = 2.0L * J * H + 4.0L * I * I - G * (Dx*Dx + Dz*Dz);
    long double c1 = 4.0L * I * H - 2.0L * G * (Ox*Dx + Oz*Dz);
    long double c0 = H * H - G * (Ox*Ox + Oz*Oz);

    auto roots = solveQuartic(c3 / c4, c2 / c4, c1 / c4, c0 / c4);

    double best_t = std::numeric_limits<double>::infinity();
    for (double t : roots) {
        if (t > 0.01 && t < best_t) best_t = t;
    }

    if (best_t == std::numeric_limits<double>::infinity()) return std::nullopt;

    double dOx = (double)Ox, dOy = (double)Oy, dOz = (double)Oz;
    double dDx = (double)Dx, dDy = (double)Dy, dDz = (double)Dz;
    double dR  = (double)R,  dr  = (double)r;
    for (int i = 0; i < 4; i++) {
        double px = dOx + best_t * dDx;
        double py = dOy + best_t * dDy;
        double pz = dOz + best_t * dDz;
        double f_val   = evaluateTorusFunction(px, py, pz, dR, dr);
        double f_prime = evaluateTorusDerivativeAlongRay(px, py, pz, dDx, dDy, dDz, dR, dr);
        if (std::abs(f_prime) > 1e-6) best_t -= f_val / f_prime;
    }

    if (best_t < epsilon) return std::nullopt;

    double lx = dOx + best_t * dDx;
    double ly = dOy + best_t * dDy;
    double lz = dOz + best_t * dDz;

    double xz_len = std::sqrt(lx * lx + lz * lz);
    Vector3f local_normal;
    if (xz_len > 1e-8) {
        double k = 1.0 - dR / xz_len;
        local_normal = unit_vector(Vector3f((float)(lx * k), (float)ly, (float)(lz * k)));
    } else {
        local_normal = Vector3f(0.f, (ly > 0 ? 1.f : -1.f), 0.f);
    }

    Vector3f world_normal = unit_vector(rotateVector(local_normal, rotation_));

    hitRecord::HitRecord record;
    record.t_ = (float)best_t;
    record.point_ = ray.at(record.t_);
    record.frontFace_ = dot(ray.direction(), world_normal) < 0.f;
    record.normal_ = record.frontFace_ ? world_normal : -world_normal;

    return record;
}

color_t Torus::getColor(const hitRecord::HitRecord& record) const
{
    (void)record;
    return color_;
}

extern "C" void registerPlugin() {
    ShapeRegistry::instance().registerShape(
        "torus", [](const libconfig::Setting& cfg) { return std::make_shared<Torus>(cfg); });
}

} // namespace shapes::torus
