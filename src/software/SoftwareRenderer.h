#pragma once

#include "Image.h"
#include "Scene.h"

enum class Shading { Wireframe, FlatColor, Gouraud, Phong };

Image renderScene(const Mesh& mesh, const Transforms& transforms, Vec3 camera, Shading shading);
