#version 450 // GLSL Version for vulkan

layout(location = 0) in vec2 position; // Takes 2D posiition from vertex buffer

void main()
{
    gl_Position = vec4(position, 0.0, 1.0); // Outputs 3D position
}

