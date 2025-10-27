/**
 * @file frustum.cpp
 * @brief Frustum culling implementation
 */

#include "frustum.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>

namespace WildCore_Engine
{
  namespace Rendering
  {
    void Frustum::update(const glm::mat4& viewProjection)
    {
      // Extract frustum planes from view-projection matrix
      // Using the Gribb/Hartmann method
      // Works with Vulkan coordinate system (Y-down handled in view matrix)
      
      // GLM uses column-major matrices, so we need to transpose our indexing
      // viewProjection[col][row] in GLM
      
      // Left plane: row 3 + row 0 (corrected for column-major)
      planes[LEFT] = glm::vec4(
        viewProjection[0][3] + viewProjection[0][0],
        viewProjection[1][3] + viewProjection[1][0],
        viewProjection[2][3] + viewProjection[2][0],
        viewProjection[3][3] + viewProjection[3][0]
      );
      
      // Right plane: row 3 - row 0 (corrected for column-major)
      planes[RIGHT] = glm::vec4(
        viewProjection[0][3] - viewProjection[0][0],
        viewProjection[1][3] - viewProjection[1][0],
        viewProjection[2][3] - viewProjection[2][0],
        viewProjection[3][3] - viewProjection[3][0]
      );
      
      // Bottom plane: row 3 + row 1 (corrected for column-major)
      planes[BOTTOM] = glm::vec4(
        viewProjection[0][3] + viewProjection[0][1],
        viewProjection[1][3] + viewProjection[1][1],
        viewProjection[2][3] + viewProjection[2][1],
        viewProjection[3][3] + viewProjection[3][1]
      );
      
      // Top plane: row 3 - row 1 (corrected for column-major)
      planes[TOP] = glm::vec4(
        viewProjection[0][3] - viewProjection[0][1],
        viewProjection[1][3] - viewProjection[1][1],
        viewProjection[2][3] - viewProjection[2][1],
        viewProjection[3][3] - viewProjection[3][1]
      );
      
      // Near plane: row 3 + row 2 (corrected for column-major)
      planes[NEAR] = glm::vec4(
        viewProjection[0][3] + viewProjection[0][2],
        viewProjection[1][3] + viewProjection[1][2],
        viewProjection[2][3] + viewProjection[2][2],
        viewProjection[3][3] + viewProjection[3][2]
      );
      
      // Far plane: row 3 - row 2 (corrected for column-major)
      planes[FAR] = glm::vec4(
        viewProjection[0][3] - viewProjection[0][2],
        viewProjection[1][3] - viewProjection[1][2],
        viewProjection[2][3] - viewProjection[2][2],
        viewProjection[3][3] - viewProjection[3][2]
      );
      
      // Normalize all planes
      for (auto& plane : planes)
      {
        normalizePlane(plane);
      }
      
      // Debug: Print planes occasionally
      static int updateCount = 0;
      if (++updateCount % 300 == 0)  // Every 5 seconds at 60fps
      {
        std::cout << "\n[Frustum] Plane equations (ax + by + cz + d = 0):\n";
        const char* planeNames[] = {"LEFT", "RIGHT", "BOTTOM", "TOP", "NEAR", "FAR"};
        for (int i = 0; i < 6; i++)
        {
          std::cout << "  " << planeNames[i] << ": (" 
                    << planes[i].x << ", " << planes[i].y << ", " 
                    << planes[i].z << ", " << planes[i].w << ")\n";
        }
      }
    }
    
    bool Frustum::isBoxVisible(const glm::vec3& min, const glm::vec3& max) const
    {
      // Debug: Track culling stats
      static int testCounter = 0;
      static int culledCount = 0;
      bool debugThisTest = (testCounter % 100000 == 0);  // Debug every 100000th test
      
      if (debugThisTest)
      {
        std::cout << "\nBox Test #" << testCounter << ": min(" << min.x << "," << min.y << "," << min.z 
                  << ") max(" << max.x << "," << max.y << "," << max.z << ")\n";
      }
      
      // Test AABB against all 6 frustum planes
      int planeIndex = 0;
      for (const auto& plane : planes)
      {
        // Get the positive vertex (furthest along the normal direction)
        glm::vec3 positiveVertex = min;
        if (plane.x >= 0) positiveVertex.x = max.x;
        if (plane.y >= 0) positiveVertex.y = max.y;
        if (plane.z >= 0) positiveVertex.z = max.z;
        
        // If positive vertex is behind plane, box is outside frustum
        float distance = glm::dot(glm::vec3(plane), positiveVertex) + plane.w;
        
        if (debugThisTest)
        {
          const char* planeName[] = {"LEFT", "RIGHT", "BOTTOM", "TOP", "NEAR", "FAR"};
          std::cout << "  Plane " << planeName[planeIndex] << ": distance=" << distance << "\n";
        }
        
        if (distance < 0)
        {
          culledCount++;
          testCounter++;
          return false;  // Culled
        }
        planeIndex++;
      }
      
      testCounter++;
      if (debugThisTest)
      {
        std::cout << "  >> VISIBLE (Total culled: " << culledCount << "/" << testCounter << ")\n";
      }
      
      return true;  // Visible
    }
    
    bool Frustum::isSphereVisible(const glm::vec3& center, float radius) const
    {
      // Test sphere against all 6 frustum planes
      for (const auto& plane : planes)
      {
        float distance = glm::dot(glm::vec3(plane), center) + plane.w;
        if (distance < -radius)
        {
          return false;  // Sphere is completely outside this plane
        }
      }
      
      return true;  // Sphere is visible
    }
    
    void Frustum::normalizePlane(glm::vec4& plane)
    {
      float length = glm::length(glm::vec3(plane));
      if (length > 0)
      {
        plane /= length;
      }
    }
    
  } // namespace Rendering
} // namespace WildCore_Engine