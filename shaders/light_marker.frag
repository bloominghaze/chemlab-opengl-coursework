#version 330 core
uniform vec3 markerColor;
uniform float markerAlpha;

out vec4 FragColor;

void main() {
    FragColor = vec4(markerColor, markerAlpha);
}
