CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -O2

CPPFLAGS = -Isrc/common

COMMON_SOURCES = src/common/Math.cpp src/common/Scene.cpp src/common/Image.cpp
COMMON_HEADERS = src/common/Math.h src/common/Scene.h src/common/Image.h
CPU_SOURCES = src/software/main.cpp src/software/SoftwareRenderer.cpp $(COMMON_SOURCES)
GL_SOURCES = src/opengl/OpenGLRenderer.cpp src/opengl/GlContext.cpp $(COMMON_SOURCES)

GL_LIBS = -lEGL -lGL

geometry: $(CPU_SOURCES) $(COMMON_HEADERS) src/software/SoftwareRenderer.h
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(CPU_SOURCES) -o geometry

geometry_gl: $(GL_SOURCES) $(COMMON_HEADERS) src/opengl/GlContext.h
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(GL_SOURCES) $(GL_LIBS) -o geometry_gl

run: geometry
	./geometry

gpu: geometry_gl
	./geometry_gl

clean:
	rm -f geometry geometry_gl main.o SoftwareRenderer.o OpenGLRenderer.o GlContext.o Math.o Scene.o Image.o

.PHONY: run gpu clean
