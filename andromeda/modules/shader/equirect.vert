#version 460 core

layout (location = 0) in vec3 aPos;
layout (location = 0) out vec3 localPos;

// Projection and view of the cube face being rendered; updated per face by the renderer.
// Loose (non-block) uniforms do not exist in Vulkan, hence the block.
layout (std140, binding = 2) uniform CubeFaceBuffer {
    mat4 proj;
    mat4 view;
};

void main() {
    localPos = aPos;
    gl_Position = proj * view * vec4(localPos, 1.0);
}