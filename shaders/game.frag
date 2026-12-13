#version 450
// Vertex colors are authored as sRGB values; the swapchain is sRGB,
// so convert to linear here and let the hardware encode back.
layout(location = 0) in vec4 vColor;
layout(location = 0) out vec4 outColor;
void main() {
    outColor = vec4(pow(vColor.rgb, vec3(2.2)), vColor.a);
}
