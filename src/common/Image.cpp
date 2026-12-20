#include "Image.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace {
constexpr int MaximumChannel = 255;

std::uint8_t toChannel(double value) {
    return static_cast<std::uint8_t>(std::lround(std::clamp(value, 0.0, 1.0) * MaximumChannel));
}
}

Pixel toPixel(Vec3 color) {
    return {toChannel(color.x), toChannel(color.y), toChannel(color.z)};
}

Image::Image(int width, int height, Vec3 background)
    : imageWidth(width), imageHeight(height),
      colorBuffer(static_cast<std::size_t>(width) * height, toPixel(background)),
      depthBuffer(colorBuffer.size(), std::numeric_limits<double>::infinity()) {}

std::size_t Image::index(int x, int y) const {
    return static_cast<std::size_t>(y) * imageWidth + x;
}

void Image::putPixel(int x, int y, Pixel color) {
    colorBuffer[index(x, y)] = color;
}

bool Image::writeDepth(int x, int y, double depth) {
    double& currentDepth = depthBuffer[index(x, y)];
    if (depth < currentDepth) {
        currentDepth = depth;
        return true;
    }
    return false;
}

void saveFrame(const std::filesystem::path& path, int width, int height,
               const std::vector<Pixel>& pixels) {
    static_assert(sizeof(Pixel) == 3, "PPM P6 requires three packed bytes per pixel");
    std::ofstream output(path, std::ios::binary);
    output << "P6\n" << width << ' ' << height << '\n' << MaximumChannel << '\n';
    output.write(reinterpret_cast<const char*>(pixels.data()), pixels.size() * sizeof(Pixel));
    output.close();
    if (!output) {
        throw std::runtime_error("Не удалось записать " + path.string());
    }
}

std::filesystem::path framePath(const std::filesystem::path& directory, int frameNumber) {
    std::ostringstream name;
    name << "frame_" << std::setfill('0') << std::setw(4) << frameNumber + 1 << ".ppm";
    return directory / name.str();
}
