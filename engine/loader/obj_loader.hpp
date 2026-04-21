#pragma once

#include "../backend/vulkan/device.hpp"
#include "../renderer/mesh.hpp"

#include <memory>
#include <string>

namespace GameEngine::Loader
{

/**
 * @brief Loads a Wavefront OBJ file into a Mesh.
 *
 * Parses positions (v) and texture coords (vt) from the file.
 * Handles face formats: v, v/vt, v/vt/vn, v//vn
 * Colors default to white (1,1,1). Normals are ignored.
 *
 * @param device VulkanDevice for mesh allocation.
 * @param filepath Path to the .obj file.
 * @return Unique pointer to populated Mesh ready for uploadToGPU().
 */
std::unique_ptr<Renderer::Mesh> loadOBJ(Graphics::VulkanDevice& device, const std::string& filepath);

} // namespace GameEngine::Loader
