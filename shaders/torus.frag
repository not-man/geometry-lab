#version 150 core

in vec3 worldPosition;
in vec3 worldNormal;
uniform vec3 cameraPosition;
uniform vec3 lightPosition;
uniform vec3 materialColor;
uniform vec4 lightingFactors;
uniform vec2 lightIntensities;

out vec4 fragmentColor;

void main() {
    vec3 normal = normalize(worldNormal);
    vec3 lightDirection = normalize(lightPosition - worldPosition);
    float normalDotLight = dot(normal, lightDirection);
    vec3 ambientColor = materialColor * (lightingFactors.x * lightIntensities.x);
    vec3 diffuseColor = materialColor
        * (lightingFactors.y * max(0.0, normalDotLight) * lightIntensities.y);
    float specularIntensity = 0.0;
    if (normalDotLight > 0.0) {
        vec3 reflection = 2.0 * normalDotLight * normal - lightDirection;
        vec3 viewDirection = normalize(cameraPosition - worldPosition);
        specularIntensity = lightingFactors.z
            * pow(max(0.0, dot(reflection, viewDirection)), lightingFactors.w) * lightIntensities.y;
    }
    vec3 specularColor = vec3(specularIntensity);
    fragmentColor = vec4(ambientColor + diffuseColor + specularColor, 1.0);
}
