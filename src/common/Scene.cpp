#include "Scene.h"

#include <algorithm>
#include <cmath>

Mat4 Transforms::mvp() const {
    return projection.multiply(view).multiply(model);
}

Mesh createCube() {
    const double side = CubeHalfSize;
    Mesh mesh{{}, {}, {}, false};
    for (Vec3 position : {
            Vec3{-side, -side, -side}, Vec3{side, -side, -side},
            Vec3{side, side, -side}, Vec3{-side, side, -side},
            Vec3{-side, -side, side}, Vec3{side, -side, side},
            Vec3{side, side, side}, Vec3{-side, side, side}}) {
        mesh.vertices.push_back({position, {}});
    }
    constexpr std::array<std::array<unsigned, 4>, 6> faces{{
        {{0, 3, 2, 1}}, {{4, 5, 6, 7}},
        {{0, 4, 7, 3}}, {{1, 2, 6, 5}},
        {{0, 1, 5, 4}}, {{3, 7, 6, 2}}
    }};
    constexpr std::array<Vec3, 6> faceColors{{
        {0.63, 0.42, 0.92}, {0.18, 0.76, 0.68}, {0.27, 0.53, 0.96},
        {0.96, 0.35, 0.42}, {0.98, 0.59, 0.28}, {0.98, 0.81, 0.35}
    }};
    for (std::size_t faceIndex = 0; faceIndex < faces.size(); faceIndex++) {
        const auto& face = faces[faceIndex];
        mesh.triangles.push_back({{face[0], face[1], face[2]}, faceColors[faceIndex]});
        mesh.triangles.push_back({{face[0], face[2], face[3]}, faceColors[faceIndex]});
    }
    mesh.edges = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6},
                  {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
    return mesh;
}

Mesh createTorus(int uSteps, int vSteps) {
    Mesh mesh{{}, {}, {}, true};
    mesh.vertices.reserve(static_cast<std::size_t>(uSteps) * vSteps);
    mesh.triangles.reserve(mesh.vertices.capacity() * 2);
    for (int uIndex = 0; uIndex < uSteps; ++uIndex) {
        const double uAngle = 2.0 * Pi * uIndex / uSteps;
        for (int vIndex = 0; vIndex < vSteps; ++vIndex) {
            const double vAngle = 2.0 * Pi * vIndex / vSteps;
            const double ringRadius = TorusMajorRadius + TorusMinorRadius * std::cos(vAngle);
            const Vec3 position{
                ringRadius * std::cos(uAngle), ringRadius * std::sin(uAngle),
                TorusMinorRadius * std::sin(vAngle)
            };
            const Vec3 normal{
                std::cos(uAngle) * std::cos(vAngle), std::sin(uAngle) * std::cos(vAngle),
                std::sin(vAngle)
            };
            mesh.vertices.push_back({position, normal});
        }
    }
    for (int uIndex = 0; uIndex < uSteps; ++uIndex) {
        for (int vIndex = 0; vIndex < vSteps; ++vIndex) {
            const int nextU = (uIndex + 1) % uSteps;
            const int nextV = (vIndex + 1) % vSteps;
            const unsigned first = uIndex * vSteps + vIndex;
            const unsigned second = nextU * vSteps + vIndex;
            const unsigned third = nextU * vSteps + nextV;
            const unsigned fourth = uIndex * vSteps + nextV;
            mesh.triangles.push_back({{first, second, third}, TorusMaterial});
            mesh.triangles.push_back({{first, third, fourth}, TorusMaterial});
        }
    }
    return mesh;
}

Transforms createTransforms(int frameNumber, int frameCount, Vec3 camera, double tilt) {
    const double angle = InitialRotation + RotationPerLoop * frameNumber / frameCount;
    const double aspect = static_cast<double>(ImageWidth) / ImageHeight;
    return {
        Mat4::rotationY(angle).multiply(Mat4::rotationX(tilt)),
        Mat4::lookAt(camera, CameraTarget, CameraUp),
        Mat4::perspective(FieldOfView, aspect, NearPlane, FarPlane)
    };
}

Vec3 applyLighting(Vec3 position, Vec3 normal, Vec3 camera, Vec3 material) {
    const Vec3 unitNormal = normalize(normal);
    const Vec3 lightDirection = normalize(LightPosition - position);
    const double normalDotLight = dot(unitNormal, lightDirection);
    const Vec3 ambientColor = material * (AmbientCoefficient * AmbientIntensity);
    const Vec3 diffuseColor = material
        * (DiffuseCoefficient * std::max(0.0, normalDotLight) * LightIntensity);
    double specularIntensity = 0.0;
    if (normalDotLight > 0.0) {
        const Vec3 reflected = unitNormal * (2.0 * normalDotLight) - lightDirection;
        const Vec3 viewDirection = normalize(camera - position);
        specularIntensity = SpecularCoefficient
            * std::pow(std::max(0.0, dot(reflected, viewDirection)), Shininess) * LightIntensity;
    }
    const Vec3 specularColor{specularIntensity, specularIntensity, specularIntensity};
    return ambientColor + diffuseColor + specularColor;
}
