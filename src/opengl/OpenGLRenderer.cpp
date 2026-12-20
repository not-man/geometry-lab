#include "GlContext.h"
#include "Image.h"
#include "Scene.h"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstddef>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace {
constexpr GLuint PositionAttribute = 0;
constexpr GLuint NormalAttribute = 1;

struct GlVertex {
    GLfloat position[3];
    GLfloat normal[3];
};

struct GlObjects {
    GLuint vertexShader = 0, fragmentShader = 0, program = 0;
    GLuint vertexArray = 0, vertexBuffer = 0, indexBuffer = 0;
    GLuint framebuffer = 0, colorBuffer = 0, depthBuffer = 0;

    ~GlObjects() {
        glDeleteFramebuffers(1, &framebuffer);
        glDeleteRenderbuffers(1, &colorBuffer);
        glDeleteRenderbuffers(1, &depthBuffer);
        glDeleteVertexArrays(1, &vertexArray);
        glDeleteBuffers(1, &vertexBuffer);
        glDeleteBuffers(1, &indexBuffer);
        glDeleteProgram(program);
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
    }
};

void compileShader(GLuint shader, const char* path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error(std::string("Не удалось открыть ") + path);
    }
    std::ostringstream stream;
    stream << input.rdbuf();
    const std::string source = stream.str();
    const char* text = source.c_str();
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled != GL_TRUE) {
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
        std::string log(length, '\0');
        glGetShaderInfoLog(shader, length, nullptr, log.data());
        throw std::runtime_error(std::string(path) + ": " + log);
    }
}

void configureProgram(GlObjects& gpu) {
    gpu.vertexShader = glCreateShader(GL_VERTEX_SHADER);
    gpu.fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    compileShader(gpu.vertexShader, "shaders/torus.vert");
    compileShader(gpu.fragmentShader, "shaders/torus.frag");
    gpu.program = glCreateProgram();
    glAttachShader(gpu.program, gpu.vertexShader);
    glAttachShader(gpu.program, gpu.fragmentShader);
    glBindAttribLocation(gpu.program, PositionAttribute, "vertexPosition");
    glBindAttribLocation(gpu.program, NormalAttribute, "vertexNormal");
    glLinkProgram(gpu.program);
    GLint linked = GL_FALSE;
    glGetProgramiv(gpu.program, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE) {
        GLint length = 0;
        glGetProgramiv(gpu.program, GL_INFO_LOG_LENGTH, &length);
        std::string log(length, '\0');
        glGetProgramInfoLog(gpu.program, length, nullptr, log.data());
        throw std::runtime_error("Сборка программы шейдеров: " + log);
    }
}

GLsizei uploadMesh(GlObjects& gpu, const Mesh& mesh) {
    std::vector<GlVertex> vertices;
    vertices.reserve(mesh.vertices.size());
    for (const Vertex& vertex : mesh.vertices) {
        const auto [x, y, z] = vertex.position;
        const auto [nx, ny, nz] = vertex.normal;
        vertices.push_back({{static_cast<GLfloat>(x), static_cast<GLfloat>(y), static_cast<GLfloat>(z)},
                            {static_cast<GLfloat>(nx), static_cast<GLfloat>(ny), static_cast<GLfloat>(nz)}});
    }
    std::vector<GLuint> indices;
    indices.reserve(mesh.triangles.size() * 3);
    for (const Triangle& triangle : mesh.triangles) {
        indices.insert(indices.end(), triangle.indices.begin(), triangle.indices.end());
    }

    // VAO запоминает формат атрибутов и EBO, а VBO содержит сами позиции и нормали.
    glGenVertexArrays(1, &gpu.vertexArray);
    glBindVertexArray(gpu.vertexArray);
    glGenBuffers(1, &gpu.vertexBuffer);
    glBindBuffer(GL_ARRAY_BUFFER, gpu.vertexBuffer);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(GlVertex), vertices.data(), GL_STATIC_DRAW);
    glGenBuffers(1, &gpu.indexBuffer);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gpu.indexBuffer);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(PositionAttribute);
    glVertexAttribPointer(PositionAttribute, 3, GL_FLOAT, GL_FALSE, sizeof(GlVertex), nullptr);
    glEnableVertexAttribArray(NormalAttribute);
    glVertexAttribPointer(NormalAttribute, 3, GL_FLOAT, GL_FALSE, sizeof(GlVertex),
                          reinterpret_cast<const void*>(offsetof(GlVertex, normal)));
    return static_cast<GLsizei>(indices.size());
}

void configureFramebuffer(GlObjects& gpu) {
    glGenFramebuffers(1, &gpu.framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, gpu.framebuffer);
    glGenRenderbuffers(1, &gpu.colorBuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, gpu.colorBuffer);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_RGB8, ImageWidth, ImageHeight);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, gpu.colorBuffer);
    glGenRenderbuffers(1, &gpu.depthBuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, gpu.depthBuffer);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, ImageWidth, ImageHeight);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, gpu.depthBuffer);
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        throw std::runtime_error("Буфер кадра OpenGL не готов.");
    }
    glViewport(0, 0, ImageWidth, ImageHeight);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glDisable(GL_DITHER);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glClearDepth(1.0);
    glEnable(GL_CULL_FACE);
    glFrontFace(GL_CCW);
    glCullFace(GL_BACK);
    glClearColor(Background.x, Background.y, Background.z, 1.0);
}

void uploadMatrix(GLint location, const Mat4& matrix) {
    std::array<GLfloat, 16> columnMajor{};
    for (int column = 0; column < 4; ++column) {
        for (int row = 0; row < 4; ++row) {
            columnMajor[column * 4 + row] = static_cast<GLfloat>(matrix.values[row][column]);
        }
    }
    glUniformMatrix4fv(location, 1, GL_FALSE, columnMajor.data());
}

void renderOpenGL(int frameCount) {
    GlContext context;
    GlObjects gpu;
    const Mesh torus = createTorus(TorusUSteps, TorusVSteps);
    configureProgram(gpu);
    const GLsizei indexCount = uploadMesh(gpu, torus);
    configureFramebuffer(gpu);

    glUseProgram(gpu.program);
    const GLint mvpLocation = glGetUniformLocation(gpu.program, "mvpMatrix");
    const GLint modelLocation = glGetUniformLocation(gpu.program, "modelMatrix");
    glUniform3f(glGetUniformLocation(gpu.program, "cameraPosition"), TorusCamera.x, TorusCamera.y, TorusCamera.z);
    glUniform3f(glGetUniformLocation(gpu.program, "lightPosition"), LightPosition.x, LightPosition.y, LightPosition.z);
    glUniform3f(glGetUniformLocation(gpu.program, "materialColor"), TorusMaterial.x, TorusMaterial.y, TorusMaterial.z);
    glUniform4f(glGetUniformLocation(gpu.program, "lightingFactors"),
                AmbientCoefficient, DiffuseCoefficient, SpecularCoefficient, Shininess);
    glUniform2f(glGetUniformLocation(gpu.program, "lightIntensities"), AmbientIntensity, LightIntensity);
    std::cout << "OpenGL: " << glGetString(GL_VERSION) << " / " << glGetString(GL_RENDERER) << '\n';

    const std::filesystem::path directory = "frames/opengl";
    std::filesystem::create_directories(directory);
    std::vector<Pixel> pixels(static_cast<std::size_t>(ImageWidth) * ImageHeight);
    double milliseconds = 0.0;
    for (int frameNumber = 0; frameNumber < frameCount; ++frameNumber) {
        const auto start = std::chrono::steady_clock::now();
        const Transforms transforms = createTransforms(frameNumber, frameCount, TorusCamera, TorusTilt);
        uploadMatrix(modelLocation, transforms.model);
        uploadMatrix(mvpLocation, transforms.mvp());
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, nullptr);
        glReadPixels(0, 0, ImageWidth, ImageHeight, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
        if (glGetError() != GL_NO_ERROR) {
            throw std::runtime_error("Сбой OpenGL при отрисовке или чтении кадра.");
        }
        milliseconds += std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - start).count();

        // OpenGL возвращает нижнюю строку первой, а PPM хранит верхнюю строку первой.
        for (int row = 0; row < ImageHeight / 2; ++row) {
            auto top = pixels.begin() + row * ImageWidth;
            auto bottom = pixels.begin() + (ImageHeight - 1 - row) * ImageWidth;
            std::swap_ranges(top, top + ImageWidth, bottom);
        }
        saveFrame(framePath(directory, frameNumber), ImageWidth, ImageHeight, pixels);
    }
    std::cout << directory.string() << "  кадров: " << frameCount << ", треугольников: "
              << torus.triangles.size() << ", рендер и чтение: " << milliseconds / frameCount << " мс/кадр\n";
}
}

int main(int argc, char* argv[]) {
    int frameCount = DefaultFrameCount;
    if (argc == 2) {
        const std::string_view input = argv[1];
        const char* end = input.data() + input.size();
        const auto result = std::from_chars(input.data(), end, frameCount);
        if (result.ec != std::errc{} || result.ptr != end || frameCount < MinimumFrameCount
            || frameCount > MaximumFrameCount) {
            frameCount = 0;
        }
    }
    if (argc > 2 || frameCount == 0) {
        std::cerr << "Запуск: ./geometry_gl [число кадров от " << MinimumFrameCount
                  << " до " << MaximumFrameCount << "]\n";
        return 1;
    }
    try {
        renderOpenGL(frameCount);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
