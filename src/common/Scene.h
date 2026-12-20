#pragma once

#include "Math.h"

#include <array>
#include <vector>

constexpr int ImageWidth = 640;
constexpr int ImageHeight = 480;
constexpr int DefaultFrameCount = 72;
constexpr int MinimumFrameCount = 1;
constexpr int MaximumFrameCount = 360;
constexpr double RotationPerLoop = 2.0 * Pi;
constexpr double InitialRotation = 0.47;
constexpr double CubeTilt = 0.3;
constexpr double TorusTilt = 0.4;
constexpr double FieldOfView = 48.0 * Pi / 180.0;
constexpr double NearPlane = 0.15;
constexpr double FarPlane = 30.0;
constexpr Vec3 CubeCamera{0.0, 0.0, 5.0};
constexpr Vec3 CloseCamera{0.0, 0.0, 2.0};
constexpr Vec3 ClipCamera{0.0, 0.0, 2.45};
constexpr Vec3 TorusCamera{0.0, 0.0, 8.0};
constexpr Vec3 CameraTarget{0.0, 0.0, 0.0};
constexpr Vec3 CameraUp{0.0, 1.0, 0.0};
constexpr Vec3 LightPosition{5.0, 5.0, 5.0};
constexpr double AmbientCoefficient = 0.21;
constexpr double DiffuseCoefficient = 0.78;
constexpr double SpecularCoefficient = 0.38;
constexpr double AmbientIntensity = 1.0;
constexpr double LightIntensity = 1.0;
constexpr double Shininess = 36.0;
constexpr Vec3 Background{0.0, 0.0, 0.0};
constexpr Vec3 EdgeColor{1.0, 1.0, 1.0};
constexpr Vec3 CubeMaterial{0.5, 0.5, 0.5};
constexpr Vec3 TorusMaterial{0.91, 0.49, 0.23};
constexpr double CubeHalfSize = 1.0;
constexpr double TorusMajorRadius = 2.0;
constexpr double TorusMinorRadius = 0.7;
constexpr int TorusUSteps = 64;
constexpr int TorusVSteps = 32;
constexpr int CoarseUSteps = 12;
constexpr int CoarseVSteps = 8;

struct Vertex {
    Vec3 position;
    Vec3 normal;
};

struct Triangle {
    std::array<unsigned, 3> indices;
    Vec3 color;
};

struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<Triangle> triangles;
    std::vector<std::array<unsigned, 2>> edges;
    bool smoothNormals;
};

struct Transforms {
    Mat4 model;
    Mat4 view;
    Mat4 projection;

    Mat4 mvp() const;
};

Mesh createCube();
Mesh createTorus(int uSteps, int vSteps);
Transforms createTransforms(int frameNumber, int frameCount, Vec3 camera, double tilt);
Vec3 applyLighting(Vec3 position, Vec3 normal, Vec3 camera, Vec3 material);
