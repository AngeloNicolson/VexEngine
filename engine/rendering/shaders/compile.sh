#!/bin/bash

# Shader compilation script
# Compiles GLSL shaders to SPIR-V and places them in build/shaders/

SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
PROJECT_ROOT="$SCRIPT_DIR/../../.."
BUILD_DIR="$PROJECT_ROOT/build"
SHADER_OUTPUT_DIR="$BUILD_DIR/shaders"

# Use system glslc if available, otherwise use Vulkan SDK
if command -v glslc &> /dev/null; then
    GLSLC="glslc"
else
    GLSLC="/home/Angel/Programs/Vulkan_SDK/1.4.313.0/x86_64/bin/glslc"
fi

# Create shader output directory in build folder
mkdir -p "$SHADER_OUTPUT_DIR"

echo "Compiling shaders to $SHADER_OUTPUT_DIR..."

# Compile vertex shader
if [ -f "$SCRIPT_DIR/simple_shader.vert" ]; then
    echo "  Compiling simple_shader.vert..."
    $GLSLC "$SCRIPT_DIR/simple_shader.vert" -o "$SHADER_OUTPUT_DIR/simple_shader.vert.spv"
fi

# Compile fragment shader
if [ -f "$SCRIPT_DIR/simple_shader.frag" ]; then
    echo "  Compiling simple_shader.frag..."
    $GLSLC "$SCRIPT_DIR/simple_shader.frag" -o "$SHADER_OUTPUT_DIR/simple_shader.frag.spv"
fi

echo "Shader compilation completed."

