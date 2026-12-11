#version 460 core

// Vulkan renames the built-in (and counts from the draw's first vertex).
#ifdef VULKAN
#define VERTEX_ID gl_VertexIndex
#else
#define VERTEX_ID gl_VertexID
#endif

layout(location = 0) out vec2 TexCoords;

void main()
{
    vec2 positions[3] = vec2[](
        vec2(-1.0, -1.0),
        vec2( 3.0, -1.0),
        vec2(-1.0,  3.0)
    );
    vec2 pos = positions[VERTEX_ID];

    TexCoords = pos * 0.5 + 0.5;
    gl_Position = vec4(pos, 0.0, 1.0);
}