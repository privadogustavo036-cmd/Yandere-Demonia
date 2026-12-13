#version 450
// Obsessive Heart Android gameplay: CPU-built colored triangles
// (academy tiles, chibi characters, HUD, touch controls) in NDC.
layout(location = 0) in vec2 inPos;
layout(location = 1) in vec4 inColor;
layout(location = 0) out vec4 vColor;
void main() {
    vColor = inColor;
    gl_Position = vec4(inPos, 0.0, 1.0);
}
