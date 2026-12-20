#version 150 core

in vec3 vertexPosition;
in vec3 vertexNormal;
uniform mat4 mvpMatrix;
uniform mat4 modelMatrix;

out vec3 worldPosition;
out vec3 worldNormal;

void main() {
    gl_Position = mvpMatrix * vec4(vertexPosition, 1.0);
    worldPosition = (modelMatrix * vec4(vertexPosition, 1.0)).xyz;
    // Матрица модели содержит только поворот.
    worldNormal = (modelMatrix * vec4(vertexNormal, 0.0)).xyz;
}
