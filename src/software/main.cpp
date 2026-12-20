#include "SoftwareRenderer.h"

#include <charconv>
#include <chrono>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {
struct Demo {
    std::string_view directory;
    Shading shading;
    Vec3 camera;
    double tilt;
};

constexpr Demo Level1{"level1", Shading::Wireframe, CubeCamera, CubeTilt};
constexpr Demo Level2{"level2", Shading::FlatColor, CubeCamera, CubeTilt};
constexpr Demo Level3{"level3", Shading::Phong, CubeCamera, CubeTilt};
constexpr Demo Level4{"level4", Shading::Phong, TorusCamera, TorusTilt};
constexpr int LightingComparisonFrame = 35;

void renderAnimation(const Mesh& mesh, Demo demo, int frameCount) {
    const std::filesystem::path directory = std::filesystem::path("frames") / demo.directory;
    std::filesystem::create_directories(directory);
    double milliseconds = 0.0;
    for (int frameNumber = 0; frameNumber < frameCount; ++frameNumber) {
        const auto start = std::chrono::steady_clock::now();
        const Transforms transforms = createTransforms(frameNumber, frameCount, demo.camera, demo.tilt);
        const Image image = renderScene(mesh, transforms, demo.camera, demo.shading);
        milliseconds += std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - start).count();
        saveFrame(framePath(directory, frameNumber), image.width(), image.height(), image.pixels());
    }
    std::cout << directory.string() << "  кадров: " << frameCount << ", треугольников: "
              << mesh.triangles.size() << ", рендер: " << milliseconds / frameCount << " мс/кадр\n";
}

void saveComparison(const Mesh& cube, const Mesh& torus) {
    const std::filesystem::path directory = "frames/compare";
    std::filesystem::create_directories(directory);
    const Transforms cubeTransforms = createTransforms(LightingComparisonFrame, DefaultFrameCount,
                                                       CubeCamera, CubeTilt);
    const Transforms torusTransforms = createTransforms(0, 1, TorusCamera, TorusTilt);
    const Image gouraud = renderScene(cube, cubeTransforms, CubeCamera, Shading::Gouraud);
    const Image phong = renderScene(cube, cubeTransforms, CubeCamera, Shading::Phong);
    const Image coarse = renderScene(createTorus(CoarseUSteps, CoarseVSteps), torusTransforms,
                                     TorusCamera, Shading::Phong);
    const Image fine = renderScene(torus, torusTransforms, TorusCamera, Shading::Phong);
    saveFrame(directory / "cube_gouraud.ppm", ImageWidth, ImageHeight, gouraud.pixels());
    saveFrame(directory / "cube_phong.ppm", ImageWidth, ImageHeight, phong.pixels());
    saveFrame(directory / "torus_12x8.ppm", ImageWidth, ImageHeight, coarse.pixels());
    saveFrame(directory / "torus_64x32.ppm", ImageWidth, ImageHeight, fine.pixels());
    std::cout << "Кадры сравнения: " << directory.string() << '\n';
}

void printUsage() {
    std::cout << "Запуск: ./geometry [1|2|3|4|all|near] [число кадров]\n"
                 "        ./geometry compare\n"
                 "По умолчанию: все уровни, " << DefaultFrameCount << " кадра на уровень.\n"
                 "Допустимое число кадров: " << MinimumFrameCount << "-" << MaximumFrameCount << ".\n";
}

int readFrameCount(std::string_view input) {
    int frameCount = 0;
    const char* end = input.data() + input.size();
    const auto result = std::from_chars(input.data(), end, frameCount);
    if (result.ec != std::errc{} || result.ptr != end || frameCount < MinimumFrameCount
        || frameCount > MaximumFrameCount) {
        throw std::invalid_argument("Неверное число кадров. См. ./geometry --help.");
    }
    return frameCount;
}
}

int main(int argc, char* argv[]) {
    try {
        const std::string_view mode = argc > 1 ? argv[1] : "all";
        if (mode == "--help" && argc == 2) {
            printUsage();
            return 0;
        }
        if (mode == "compare" && argc == 2) {
            saveComparison(createCube(), createTorus(TorusUSteps, TorusVSteps));
            return 0;
        }
        if (argc > 3 || (mode != "all" && mode != "1" && mode != "2" && mode != "3"
                         && mode != "4" && mode != "near")) {
            printUsage();
            return 1;
        }
        const int frameCount = argc == 3 ? readFrameCount(argv[2]) : DefaultFrameCount;
        const Mesh cube = createCube();
        if (mode == "all" || mode == "1") {
            renderAnimation(cube, Level1, frameCount);
        }
        if (mode == "all" || mode == "2") {
            renderAnimation(cube, Level2, frameCount);
        }
        if (mode == "all" || mode == "3") {
            renderAnimation(cube, Level3, frameCount);
        }
        if (mode == "all" || mode == "4") {
            renderAnimation(createTorus(TorusUSteps, TorusVSteps), Level4, frameCount);
        }
        if (mode == "near") {
            renderAnimation(cube, {"near", Shading::Wireframe, CloseCamera, CubeTilt}, frameCount);
            renderAnimation(cube, {"clip_wire", Shading::Wireframe, ClipCamera, CubeTilt}, frameCount);
            renderAnimation(cube, {"clip_solid", Shading::FlatColor, ClipCamera, CubeTilt}, frameCount);
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
