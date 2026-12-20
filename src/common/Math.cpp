#include "Math.h"

#include <cmath>

Vec3 operator+(Vec3 left, Vec3 right) {
    return {left.x + right.x, left.y + right.y, left.z + right.z};
}

Vec3 operator-(Vec3 left, Vec3 right) {
    return {left.x - right.x, left.y - right.y, left.z - right.z};
}

Vec3 operator*(Vec3 vector, double factor) {
    return {vector.x * factor, vector.y * factor, vector.z * factor};
}

double dot(Vec3 left, Vec3 right) {
    return left.x * right.x + left.y * right.y + left.z * right.z;
}

Vec3 cross(Vec3 left, Vec3 right) {
    return {
        left.y * right.z - left.z * right.y,
        left.z * right.x - left.x * right.z,
        left.x * right.y - left.y * right.x
    };
}

Vec3 normalize(Vec3 vector) {
    const double length = std::sqrt(dot(vector, vector));
    return length > 0.0 ? vector * (1.0 / length) : Vec3{};
}

Mat4 Mat4::identity() {
    Mat4 matrix;
    for (int row = 0; row < 4; ++row) {
        matrix.values[row][row] = 1.0;
    }
    return matrix;
}

Mat4 Mat4::translation(Vec3 offset) {
    Mat4 matrix = identity();
    matrix.values[0][3] = offset.x;
    matrix.values[1][3] = offset.y;
    matrix.values[2][3] = offset.z;
    return matrix;
}

Mat4 Mat4::rotationX(double angle) {
    Mat4 matrix = identity();
    matrix.values[1][1] = std::cos(angle);
    matrix.values[1][2] = -std::sin(angle);
    matrix.values[2][1] = std::sin(angle);
    matrix.values[2][2] = std::cos(angle);
    return matrix;
}

Mat4 Mat4::rotationY(double angle) {
    Mat4 matrix = identity();
    matrix.values[0][0] = std::cos(angle);
    matrix.values[0][2] = std::sin(angle);
    matrix.values[2][0] = -std::sin(angle);
    matrix.values[2][2] = std::cos(angle);
    return matrix;
}

Mat4 Mat4::lookAt(Vec3 eye, Vec3 target, Vec3 up) {
    const Vec3 forward = normalize(target - eye);
    const Vec3 right = normalize(cross(forward, up));
    const Vec3 cameraUp = cross(right, forward);
    Mat4 worldToCameraRotation = identity();
    worldToCameraRotation.values[0] = {right.x, right.y, right.z, 0.0};
    worldToCameraRotation.values[1] = {cameraUp.x, cameraUp.y, cameraUp.z, 0.0};
    worldToCameraRotation.values[2] = {-forward.x, -forward.y, -forward.z, 0.0};
    return worldToCameraRotation.multiply(translation(eye * -1.0));
}

Mat4 Mat4::perspective(double fieldOfView, double aspect, double nearPlane, double farPlane) {
    const double halfAngleTangent = std::tan(fieldOfView / 2.0);
    const double depthRange = farPlane - nearPlane;
    Mat4 matrix;
    matrix.values[0][0] = 1.0 / (aspect * halfAngleTangent);
    matrix.values[1][1] = 1.0 / halfAngleTangent;
    matrix.values[2][2] = -(farPlane + nearPlane) / depthRange;
    matrix.values[2][3] = -(2.0 * farPlane * nearPlane) / depthRange;
    matrix.values[3][2] = -1.0;
    return matrix;
}

Vec4 Mat4::transform(Vec4 vector) const {
    const std::array<double, 4> input{vector.x, vector.y, vector.z, vector.w};
    std::array<double, 4> output{};
    for (int row = 0; row < 4; ++row) {
        for (int column = 0; column < 4; ++column) {
            output[row] += values[row][column] * input[column];
        }
    }
    return {output[0], output[1], output[2], output[3]};
}

Mat4 Mat4::multiply(const Mat4& other) const {
    Mat4 result;
    for (int row = 0; row < 4; ++row) {
        for (int column = 0; column < 4; ++column) {
            for (int entry = 0; entry < 4; ++entry) {
                result.values[row][column] += values[row][entry] * other.values[entry][column];
            }
        }
    }
    return result;
}
