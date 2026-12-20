#pragma once

#include <array>

constexpr double Pi = 3.14159265358979323846;

struct Vec3 {
    double x, y, z;
};

Vec3 operator+(Vec3 left, Vec3 right);
Vec3 operator-(Vec3 left, Vec3 right);
Vec3 operator*(Vec3 vector, double factor);
double dot(Vec3 left, Vec3 right);
Vec3 cross(Vec3 left, Vec3 right);
Vec3 normalize(Vec3 vector);

struct Vec4 {
    double x, y, z, w;

    Vec3 xyz() const { return {x, y, z}; }
};

struct Mat4 {
    std::array<std::array<double, 4>, 4> values{};

    static Mat4 identity();
    static Mat4 translation(Vec3 offset);
    static Mat4 rotationX(double angle);
    static Mat4 rotationY(double angle);
    static Mat4 lookAt(Vec3 eye, Vec3 target, Vec3 up);
    static Mat4 perspective(double fieldOfView, double aspect, double nearPlane, double farPlane);

    Vec4 transform(Vec4 vector) const;
    Mat4 multiply(const Mat4& other) const;
};
