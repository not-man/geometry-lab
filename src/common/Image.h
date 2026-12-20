#pragma once

#include "Math.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

struct Pixel {
    std::uint8_t red, green, blue;
};

Pixel toPixel(Vec3 color);
void saveFrame(const std::filesystem::path& path, int width, int height,
               const std::vector<Pixel>& pixels);
std::filesystem::path framePath(const std::filesystem::path& directory, int frameNumber);

class Image {
public:
    Image(int width, int height, Vec3 background);
    int width() const { return imageWidth; }
    int height() const { return imageHeight; }
    const std::vector<Pixel>& pixels() const { return colorBuffer; }
    void putPixel(int x, int y, Pixel color);
    bool writeDepth(int x, int y, double depth);

private:
    std::size_t index(int x, int y) const;

    int imageWidth, imageHeight;
    std::vector<Pixel> colorBuffer;
    std::vector<double> depthBuffer;
};
