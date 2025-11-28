#pragma once

#include "vec3.hpp"
#include <cstdint>
#include <iostream>
#include <vector>

class FrameBuffer
{
  private:
    int WIDTH, HEIGHT;

  public:
    std::vector<vec3> pixels;

    FrameBuffer(int width, int height)
    {
        this->WIDTH = width;
        this->HEIGHT = height;
        pixels.resize(width * height);
    }

    void setPixel(int x, int y, vec3 color)
    {
        int index = y * WIDTH + x;
        pixels[index] = color;
    };

    vec3 getPixel(int x, int y)
    {
        int index = y * WIDTH + x;
        return pixels[index];
    };

    int getWidth() const
    {
        return WIDTH;
    }
    int getHeight() const
    {
        return HEIGHT;
    }

    // Set each pixel to black to clear screen
    void clear(vec3 color = vec3(0.0f, 0.0f, 0.0f))
    {
        for (int i = 0; i < pixels.size(); i++)
        {
            pixels[i] = color;
        }
    }

    // Convert framebuffer to RGBA bytes for Vulkan
    std::vector<uint8_t> getPixelData() const
    {
        std::vector<uint8_t> data(WIDTH * HEIGHT * 4); // RGBA format
        for (int i = 0; i < pixels.size(); i++)
        {
            // Clamp values between 0.0 and 1.0, then convert to 0-255
            float r = pixels[i].x < 0.0f ? 0.0f : (pixels[i].x > 1.0f ? 1.0f : pixels[i].x);
            float g = pixels[i].y < 0.0f ? 0.0f : (pixels[i].y > 1.0f ? 1.0f : pixels[i].y);
            float b = pixels[i].z < 0.0f ? 0.0f : (pixels[i].z > 1.0f ? 1.0f : pixels[i].z);

            data[i * 4 + 0] = static_cast<uint8_t>(r * 255.0f); // R
            data[i * 4 + 1] = static_cast<uint8_t>(g * 255.0f); // G
            data[i * 4 + 2] = static_cast<uint8_t>(b * 255.0f); // B
            data[i * 4 + 3] = 255;                              // A (fully opaque)
        }
        return data;
    }
};
