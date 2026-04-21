#version 450

// Vertex attributes (from InterleavedVertex)
layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inColor;
layout(location = 2) in vec2 inUV;

// Push constants - MVP matrix (64 bytes, fits in minimum guaranteed 128 bytes)
layout(push_constant) uniform PushConstants {
    mat4 mvp;
} push;

// Output to fragment shader
layout(location = 0) out vec3 fragColor;

void main()
{
    // Transform vertex by Model-View-Projection matrix
    gl_Position = push.mvp * vec4(inPosition, 1.0);
    fragColor = inColor;
}
