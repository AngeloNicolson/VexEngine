#include "obj_loader.hpp"

#include <fstream>
#include <memory>
#include <sstream>
#include <stdexcept>

namespace GameEngine::Loader
{

std::unique_ptr<Renderer::Mesh> loadOBJ(Graphics::VulkanDevice& device, const std::string& filepath)
{
    std::ifstream file(filepath);
    if (!file.is_open())
    {
        throw std::runtime_error("Failed to open OBJ file: " + filepath);
    }

    // Temporary storage for indexed data from file
    std::vector<glm::vec3> tempPositions;
    std::vector<glm::vec2> tempUVs;

    // Final de-indexed data for mesh
    std::vector<glm::vec3> positions;
    std::vector<glm::vec3> colors;
    std::vector<glm::vec2> uvs;

    std::string line;
    while (std::getline(file, line))
    {
        std::istringstream iss(line);
        std::string prefix;
        iss >> prefix;

        if (prefix == "v")
        {
            // Vertex position: v x y z
            glm::vec3 pos;
            iss >> pos.x >> pos.y >> pos.z;
            tempPositions.push_back(pos);
        }
        else if (prefix == "vt")
        {
            // Texture coordinate: vt u v
            glm::vec2 uv;
            iss >> uv.x >> uv.y;
            tempUVs.push_back(uv);
        }
        else if (prefix == "f")
        {
            // Face: f v1/vt1/vn1 v2/vt2/vn2 v3/vt3/vn3 ...
            // Can also be: v, v/vt, v//vn
            std::string vertexData;
            std::vector<std::pair<int, int>> faceIndices; // position index, uv index

            while (iss >> vertexData)
            {
                int posIdx = 0, uvIdx = 0;

                // Parse v/vt/vn or v/vt or v//vn or v
                size_t firstSlash = vertexData.find('/');
                if (firstSlash == std::string::npos)
                {
                    // Just position index
                    posIdx = std::stoi(vertexData);
                }
                else
                {
                    posIdx = std::stoi(vertexData.substr(0, firstSlash));

                    size_t secondSlash = vertexData.find('/', firstSlash + 1);
                    if (secondSlash == std::string::npos)
                    {
                        // v/vt format
                        if (firstSlash + 1 < vertexData.size())
                        {
                            uvIdx = std::stoi(vertexData.substr(firstSlash + 1));
                        }
                    }
                    else
                    {
                        // v/vt/vn or v//vn format
                        if (secondSlash > firstSlash + 1)
                        {
                            uvIdx = std::stoi(vertexData.substr(firstSlash + 1, secondSlash - firstSlash - 1));
                        }
                        // Ignore normal index
                    }
                }

                faceIndices.push_back({posIdx, uvIdx});
            }

            // Triangulate face (fan triangulation for convex polygons)
            for (size_t i = 1; i + 1 < faceIndices.size(); ++i)
            {
                // Triangle: vertex 0, vertex i, vertex i+1
                for (int j : {0, static_cast<int>(i), static_cast<int>(i + 1)})
                {
                    auto [posIdx, uvIdx] = faceIndices[j];

                    // OBJ indices are 1-based, convert to 0-based
                    // Negative indices count from end
                    if (posIdx < 0)
                        posIdx = static_cast<int>(tempPositions.size()) + posIdx + 1;
                    if (uvIdx < 0)
                        uvIdx = static_cast<int>(tempUVs.size()) + uvIdx + 1;

                    positions.push_back(tempPositions[posIdx - 1]);
                    colors.push_back(glm::vec3(1.0f, 1.0f, 1.0f)); // Default white

                    if (uvIdx > 0 && uvIdx <= static_cast<int>(tempUVs.size()))
                    {
                        uvs.push_back(tempUVs[uvIdx - 1]);
                    }
                    else
                    {
                        uvs.push_back(glm::vec2(0.0f, 0.0f)); // Default UV
                    }
                }
            }
        }
        // Ignore: vn (normals), mtllib, usemtl, o, g, s, comments (#)
    }

    auto mesh = std::make_unique<Renderer::Mesh>(device);
    mesh->setPositions(positions);
    mesh->setColors(colors);
    mesh->setUVs(uvs);

    return mesh;
}

} // namespace GameEngine::Loader
