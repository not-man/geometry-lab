#include "SoftwareRenderer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>

namespace {
constexpr int PlaneCount = 6;
constexpr double PixelCenter = 0.5;
constexpr double NdcHalfRange = 0.5;
constexpr double MinimumArea = 1e-10;

struct ClipVertex {
    Vec4 coordinates;
    Vec3 position;
    Vec3 normal;
    Vec3 color;
};

struct ScreenVertex {
    double x, y, depth, inverseW;
    Vec3 position, normal, color;
};

double planeDistance(Vec4 point, int plane) { // >0 внутри
    switch (plane) {
        case 0: return point.w + point.z; // ближняя плоскость
        case 1: return point.w - point.z; // дальняя плоскость
        case 2: return point.w + point.x; // левая
        case 3: return point.w - point.x; // правая
        case 4: return point.w + point.y; // нижняя
        default: return point.w - point.y; // верхняя
    }
}

unsigned outsidePlanes(Vec4 point) { 
    unsigned code = 0;
    for (int plane = 0; plane < PlaneCount; ++plane) {
        if (planeDistance(point, plane) < 0.0) {
            code |= 1U << plane;
        }
    }
    return code;
}

ClipVertex interpolate(const ClipVertex& first, const ClipVertex& second, double firstDistance,
                       double secondDistance) {
    const double ratio = firstDistance / (firstDistance - secondDistance);
    const Vec4 a = first.coordinates;
    const Vec4 b = second.coordinates;
    return {
        {a.x + (b.x - a.x) * ratio, a.y + (b.y - a.y) * ratio,
         a.z + (b.z - a.z) * ratio, a.w + (b.w - a.w) * ratio},
        first.position + (second.position - first.position) * ratio,
        first.normal + (second.normal - first.normal) * ratio,
        first.color + (second.color - first.color) * ratio
    };
}

bool clipEdge(ClipVertex& first, ClipVertex& second) {
    for (int plane = 0; plane < PlaneCount; ++plane) {
        const double firstDistance = planeDistance(first.coordinates, plane);
        const double secondDistance = planeDistance(second.coordinates, plane);
        if (firstDistance < 0.0 && secondDistance < 0.0) {
            return false;
        }
        if (firstDistance < 0.0) {
            first = interpolate(first, second, firstDistance, secondDistance);
        } else if (secondDistance < 0.0) {
            second = interpolate(first, second, firstDistance, secondDistance);
        }
    }
    return first.coordinates.w > 0.0 && second.coordinates.w > 0.0;
}

std::vector<ClipVertex> clipTriangle(const std::array<ClipVertex, 3>& triangle, unsigned planes) {
    std::vector<ClipVertex> polygon(triangle.begin(), triangle.end());
    std::vector<ClipVertex> nextPolygon;
    for (int plane = 0; plane < PlaneCount && !polygon.empty(); ++plane) {
        if ((planes & (1U << plane)) == 0) {
            continue;
        }
        nextPolygon.clear();
        ClipVertex previous = polygon.back();
        double previousDistance = planeDistance(previous.coordinates, plane);
        for (const ClipVertex& current : polygon) {
            const double currentDistance = planeDistance(current.coordinates, plane);
            if ((previousDistance < 0.0) != (currentDistance < 0.0)) {
                nextPolygon.push_back(interpolate(previous, current, previousDistance, currentDistance));
            }
            if (currentDistance >= 0.0) {
                nextPolygon.push_back(current);
            }
            previous = current;
            previousDistance = currentDistance;
        }
        polygon.swap(nextPolygon);
    }
    return polygon;
}

ScreenVertex projectVertex(const ClipVertex& vertex, const Image& image) { 
    const Vec4 point = vertex.coordinates;
    const double inverseW = 1.0 / point.w;
    const Vec3 ndc{point.x * inverseW, point.y * inverseW, point.z * inverseW};
    return {
        (ndc.x + 1.0) * NdcHalfRange * image.width(),
        (1.0 - ndc.y) * NdcHalfRange * image.height(),
        ndc.z, inverseW, vertex.position, vertex.normal, vertex.color
    };
}

void drawLine(Image& image, ScreenVertex first, ScreenVertex second) {
    int x = std::clamp(static_cast<int>(std::floor(first.x)), 0, image.width() - 1);
    int y = std::clamp(static_cast<int>(std::floor(first.y)), 0, image.height() - 1);
    const int endX = std::clamp(static_cast<int>(std::floor(second.x)), 0, image.width() - 1);
    const int endY = std::clamp(static_cast<int>(std::floor(second.y)), 0, image.height() - 1);
    const int deltaX = std::abs(endX - x);
    const int deltaY = -std::abs(endY - y);
    const int stepX = x < endX ? 1 : -1;
    const int stepY = y < endY ? 1 : -1;
    const Pixel color = toPixel(EdgeColor);
    int error = deltaX + deltaY;
    while (true) {
        image.putPixel(x, y, color);
        if (x == endX && y == endY) {
            break;
        }
        const int doubledError = 2 * error;
        if (doubledError >= deltaY) {
            error += deltaY;
            x += stepX;
        }
        if (doubledError <= deltaX) {
            error += deltaX;
            y += stepY;
        }
    }
}

double edgeValue(ScreenVertex first, ScreenVertex second, double x, double y) {
    return (second.x - first.x) * (y - first.y) - (second.y - first.y) * (x - first.x);
}

bool includesBoundary(ScreenVertex first, ScreenVertex second) { 
    const double deltaY = second.y - first.y;
    return deltaY < 0.0 || (deltaY == 0.0 && second.x > first.x);
}

bool insideEdge(double value, bool includeBoundary) { 
    return value > 0.0 || (value == 0.0 && includeBoundary);
}

void rasterizeTriangle(Image& image, const ClipVertex& first, const ClipVertex& second,
                       const ClipVertex& third, Vec3 camera, Vec3 material, Shading shading) {
    if (first.coordinates.w <= 0.0 || second.coordinates.w <= 0.0 || third.coordinates.w <= 0.0) {
        return;
    }
    const ScreenVertex a = projectVertex(first, image);
    ScreenVertex b = projectVertex(second, image);
    ScreenVertex c = projectVertex(third, image);
    const double signedArea = edgeValue(a, b, c.x, c.y);
    if (signedArea >= -MinimumArea) {
        return;
    }
    std::swap(b, c);

    const int minX = std::max(0, static_cast<int>(std::floor(std::min({a.x, b.x, c.x}))));
    const int maxX = std::min(image.width() - 1, static_cast<int>(std::ceil(std::max({a.x, b.x, c.x}))));
    const int minY = std::max(0, static_cast<int>(std::floor(std::min({a.y, b.y, c.y}))));
    const int maxY = std::min(image.height() - 1, static_cast<int>(std::ceil(std::max({a.y, b.y, c.y}))));
    const bool includeBC = includesBoundary(b, c);
    const bool includeCA = includesBoundary(c, a);
    const bool includeAB = includesBoundary(a, b);
    const Pixel flatPixel = toPixel(material);
    const double inverseArea = 1.0 / -signedArea;

    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            const double centerX = x + PixelCenter;
            const double centerY = y + PixelCenter;
            const double edgeBC = edgeValue(b, c, centerX, centerY);
            const double edgeCA = edgeValue(c, a, centerX, centerY);
            const double edgeAB = edgeValue(a, b, centerX, centerY);
            if (!insideEdge(edgeBC, includeBC) || !insideEdge(edgeCA, includeCA)
                || !insideEdge(edgeAB, includeAB)) {
                continue;
            }

            const double weightA = edgeBC * inverseArea;
            const double weightB = edgeCA * inverseArea;
            const double weightC = edgeAB * inverseArea;
            const double depth = a.depth * weightA + b.depth * weightB + c.depth * weightC;
            if (!image.writeDepth(x, y, depth)) {
                continue;
            }
            if (shading == Shading::FlatColor) {
                image.putPixel(x, y, flatPixel);
                continue;
            }

            const double correctedA = weightA * a.inverseW;
            const double correctedB = weightB * b.inverseW;
            const double correctedC = weightC * c.inverseW;
            const double total = correctedA + correctedB + correctedC;
            if (shading == Shading::Gouraud) {
                const Vec3 color = (a.color * correctedA + b.color * correctedB
                                    + c.color * correctedC) * (1.0 / total);
                image.putPixel(x, y, toPixel(color));
            } else {
                const Vec3 position = (a.position * correctedA + b.position * correctedB
                                       + c.position * correctedC) * (1.0 / total);
                const Vec3 normal = (a.normal * correctedA + b.normal * correctedB
                                     + c.normal * correctedC) * (1.0 / total);
                image.putPixel(x, y, toPixel(applyLighting(position, normal, camera, material)));
            }
        }
    }
}

std::vector<ClipVertex> transformMesh(const Mesh& mesh, const Transforms& transforms) {
    const Mat4 mvp = transforms.mvp();
    std::vector<ClipVertex> transformed;
    transformed.reserve(mesh.vertices.size());
    for (const Vertex& vertex : mesh.vertices) {
        const Vec3 position = vertex.position;
        const Vec3 normal = vertex.normal;
        const Vec4 point{position.x, position.y, position.z, 1.0};
        const Vec4 direction{normal.x, normal.y, normal.z, 0.0};
        transformed.push_back({mvp.transform(point), transforms.model.transform(point).xyz(),
                               transforms.model.transform(direction).xyz(), {}});
    }
    return transformed;
}
}

Image renderScene(const Mesh& mesh, const Transforms& transforms, Vec3 camera, Shading shading) {
    Image image(ImageWidth, ImageHeight, Background);
    const std::vector<ClipVertex> vertices = transformMesh(mesh, transforms);
    if (shading == Shading::Wireframe) {
        for (const auto& edge : mesh.edges) {
            ClipVertex first = vertices[edge[0]];
            ClipVertex second = vertices[edge[1]];
            if (clipEdge(first, second)) {
                drawLine(image, projectVertex(first, image), projectVertex(second, image));
            }
        }
        return image;
    }

    for (const Triangle& triangle : mesh.triangles) {
        std::array<ClipVertex, 3> corners{
            vertices[triangle.indices[0]], vertices[triangle.indices[1]], vertices[triangle.indices[2]]
        };
        const unsigned firstCode = outsidePlanes(corners[0].coordinates);
        const unsigned secondCode = outsidePlanes(corners[1].coordinates);
        const unsigned thirdCode = outsidePlanes(corners[2].coordinates);
        if ((firstCode & secondCode & thirdCode) != 0) {
            continue;
        }

        const Vec3 material = shading == Shading::FlatColor || mesh.smoothNormals
            ? triangle.color : CubeMaterial;
        if (!mesh.smoothNormals && shading != Shading::FlatColor) {
            const Vec3 edgeAB = corners[1].position - corners[0].position;
            const Vec3 edgeAC = corners[2].position - corners[0].position;
            const Vec3 faceNormal = normalize(cross(edgeAB, edgeAC));
            for (ClipVertex& corner : corners) {
                corner.normal = faceNormal;
            }
        }
        if (shading == Shading::Gouraud) {
            for (ClipVertex& corner : corners) {
                corner.color = applyLighting(corner.position, corner.normal, camera, material);
            }
        }
        const unsigned crossedPlanes = firstCode | secondCode | thirdCode;
        if (crossedPlanes == 0) {
            rasterizeTriangle(image, corners[0], corners[1], corners[2], camera, material, shading);
            continue;
        }

        const std::vector<ClipVertex> polygon = clipTriangle(corners, crossedPlanes);
        for (std::size_t cornerIndex = 2; cornerIndex < polygon.size(); ++cornerIndex) {
            rasterizeTriangle(image, polygon[0], polygon[cornerIndex - 1], polygon[cornerIndex],
                              camera, material, shading);
        }
    }
    return image;
}
