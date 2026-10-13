#pragma once

#include <cmath>
#include <ostream>

class Vector3f {
public:
    float x_;
    float y_;
    float z_;

    constexpr Vector3f() : x_(0), y_(0), z_(0) {}
    constexpr Vector3f(int x, int y, int z) : x_(x), y_(y), z_(z) {}
    constexpr Vector3f(float x, float y, float z) : x_(x), y_(y), z_(z) {}
    constexpr Vector3f(double x, double y, double z) : x_(x), y_(y), z_(z) {}

    Vector3f operator-() const {
        return Vector3f(-x_, -y_, -z_);
    }

    Vector3f& operator+=(const Vector3f& v) {
        x_ += v.x_;
        y_ += v.y_;
        z_ += v.z_;
        return *this;
    }

    bool operator==(const Vector3f& v) const {
        return x_ == v.x_ && y_ == v.y_ && z_ == v.z_;
    }

    bool operator!=(const Vector3f& v) const {
        return x_ != v.x_ || y_ != v.y_ || z_ != v.z_;
    }

    Vector3f& operator*=(double t) {
        x_ *= t;
        y_ *= t;
        z_ *= t;
        return *this;
    }

    bool operator<=(const Vector3f& v) const {
        return (x_ <= v.x_ || y_ <= v.y_ || z_ <= v.z_);
    }

    Vector3f& operator/=(double t) {
        return *this *= 1 / t;
    }

    float length() const {
        return std::sqrt(x_ * x_ + y_ * y_ + z_ * z_);
    }

    float length_sq() const {
        return x_ * x_ + y_ * y_ + z_ * z_;
    }

    const float& operator[](int i) const {
        i %= 3;
        if (i == 0)
            return x_;
        else if (i == 1)
            return y_;
        else
            return z_;
    }
};

constexpr float nanfloat = std::numeric_limits<float>::quiet_NaN();
constexpr Vector3f miss_vector(nanfloat, nanfloat, nanfloat);

constexpr float inffloat = std::numeric_limits<float>::infinity();
constexpr Vector3f inf_vector(inffloat, inffloat, inffloat);

inline std::ostream& operator<<(std::ostream& out, const Vector3f& v) {
    return out << v.x_ << ' ' << v.y_ << ' ' << v.z_;
}

inline Vector3f operator+(const Vector3f& u, const Vector3f& v) {
    return Vector3f(u.x_ + v.x_, u.y_ + v.y_, u.z_ + v.z_);
}

inline Vector3f operator-(const Vector3f& u, const Vector3f& v) {
    return Vector3f(u.x_ - v.x_, u.y_ - v.y_, u.z_ - v.z_);
}

inline Vector3f operator-(const Vector3f& u, const double v) {
    return Vector3f(u.x_ - v, u.y_ - v, u.z_ - v);
}

inline Vector3f operator+(const Vector3f& u, const double v) {
    return Vector3f(u.x_ + v, u.y_ + v, u.z_ + v);
}

inline Vector3f operator*(const Vector3f& u, const Vector3f& v) {
    return Vector3f(u.x_ * v.x_, u.y_ * v.y_, u.z_ * v.z_);
}

inline Vector3f operator*(double t, const Vector3f& v) {
    return Vector3f(t * v.x_, t * v.y_, t * v.z_);
}

inline Vector3f operator*(const Vector3f& v, double t) {
    return t * v;
}

inline Vector3f operator/(const Vector3f& v, double t) {
    return (1 / t) * v;
}

inline double dot(const Vector3f& u, const Vector3f& v) {
    return u.x_ * v.x_ + u.y_ * v.y_ + u.z_ * v.z_;
}

inline Vector3f cross(const Vector3f& u, const Vector3f& v) {
    return Vector3f(u.y_ * v.z_ - u.z_ * v.y_, u.z_ * v.x_ - u.x_ * v.z_, u.x_ * v.y_ - u.y_ * v.x_);
}

inline Vector3f unit_vector(const Vector3f& v) {
    return v / v.length();
}

inline Vector3f abs(const Vector3f& v) {
    return { std::fabs(v.x_), std::fabs(v.y_), std::fabs(v.z_) };
}

inline Vector3f pow(const Vector3f& u, const Vector3f& v) {
    return { std::pow(u.x_, v.x_), std::pow(u.y_, v.y_), std::pow(u.z_, v.z_) };
}

inline Vector3f rotateX(const Vector3f& v, float angle) {
    float s = std::sin(angle);
    float c = std::cos(angle);
    return { v.x_, c * v.y_ - s * v.z_, s * v.y_ + c * v.z_ };
}

inline Vector3f rotateY(const Vector3f& v, float angle) {
    float s = std::sin(angle);
    float c = std::cos(angle);
    return { c * v.x_ + s * v.z_, v.y_, -s * v.x_ + c * v.z_ };
}

inline Vector3f rotateZ(const Vector3f& v, float angle) {
    float s = std::sin(angle);
    float c = std::cos(angle);
    return { c * v.x_ - s * v.y_, s * v.x_ + c * v.y_, v.z_ };
}

inline Vector3f rotateVector(const Vector3f& v, const Vector3f& rotation) {
    Vector3f rotated = rotateX(v, rotation.x_);
    rotated = rotateY(rotated, rotation.y_);
    return rotateZ(rotated, rotation.z_);
}

inline Vector3f inverseRotateVector(const Vector3f& v, const Vector3f& rotation) {
    Vector3f rotated = rotateZ(v, -rotation.z_);
    rotated = rotateY(rotated, -rotation.y_);
    return rotateX(rotated, -rotation.x_);
}

inline Vector3f min(const Vector3f &u, const Vector3f &v) {
    return { std::min(u.x_, v.x_), std::min(u.y_, v.y_), std::min(u.z_, v.z_) };
}

inline Vector3f max(const Vector3f &u, const Vector3f &v) {
    return { std::max(u.x_, v.x_), std::max(u.y_, v.y_), std::max(u.z_, v.z_) };
}
