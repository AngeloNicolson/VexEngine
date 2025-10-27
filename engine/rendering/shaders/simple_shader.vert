#version 460

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 color;

// Instance data - transform matrix (only used in instanced rendering)
// Locations 2-5 are the 4 columns of the mat4
layout(location = 2) in mat4 instanceMatrix;

layout(location = 0) out vec3 fragColor;

// Push constants for camera matrices + model (for non-instanced)
layout(push_constant) uniform Push {
    mat4 modelMatrix;  // Used in non-instanced path
    mat4 viewMatrix;
    mat4 projectionMatrix;
} push;

void main() 
{
    // In instanced rendering, the instanceMatrix will have valid data
    // In non-instanced, we use the push constant model matrix
    // We detect instancing by checking if modelMatrix is identity (set in instanced path)
    mat4 modelTransform = (push.modelMatrix == mat4(1.0)) ? instanceMatrix : push.modelMatrix;
    
    gl_Position = push.projectionMatrix * push.viewMatrix * modelTransform * vec4(position, 1.0);
    fragColor = color;
}