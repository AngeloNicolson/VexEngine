/**
 * @file debug_renderer.hpp
 * @brief Debug rendering utilities for lines, frustums, etc.
 */

#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <vulkan/vulkan.h>

namespace WildCore_Engine
{
  namespace Rendering
  {
    /**
     * @struct DebugLine
     * @brief A line segment for debug rendering
     */
    struct DebugLine
    {
      glm::vec3 start;
      glm::vec3 end;
      glm::vec3 color;
    };
    
    /**
     * @class DebugRenderer
     * @brief Renders debug primitives like lines, frustums, AABBs
     */
    class DebugRenderer
    {
    public:
      DebugRenderer() = default;
      ~DebugRenderer() = default;
      
      /**
       * @brief Add a line to be rendered this frame
       */
      void addLine(const glm::vec3& start, const glm::vec3& end, const glm::vec3& color = glm::vec3(1.0f))
      {
        lines.push_back({start, end, color});
      }
      
      /**
       * @brief Add a frustum outline
       */
      void addFrustum(const glm::vec3 corners[8], const glm::vec3& color = glm::vec3(1.0f, 0.0f, 0.0f))
      {
        // Near plane
        addLine(corners[0], corners[1], color);
        addLine(corners[1], corners[2], color);
        addLine(corners[2], corners[3], color);
        addLine(corners[3], corners[0], color);
        
        // Far plane
        addLine(corners[4], corners[5], color);
        addLine(corners[5], corners[6], color);
        addLine(corners[6], corners[7], color);
        addLine(corners[7], corners[4], color);
        
        // Connecting lines
        addLine(corners[0], corners[4], color);
        addLine(corners[1], corners[5], color);
        addLine(corners[2], corners[6], color);
        addLine(corners[3], corners[7], color);
      }
      
      /**
       * @brief Add an axis-aligned bounding box
       */
      void addAABB(const glm::vec3& min, const glm::vec3& max, const glm::vec3& color = glm::vec3(0.0f, 1.0f, 0.0f))
      {
        // Bottom face
        addLine(glm::vec3(min.x, min.y, min.z), glm::vec3(max.x, min.y, min.z), color);
        addLine(glm::vec3(max.x, min.y, min.z), glm::vec3(max.x, min.y, max.z), color);
        addLine(glm::vec3(max.x, min.y, max.z), glm::vec3(min.x, min.y, max.z), color);
        addLine(glm::vec3(min.x, min.y, max.z), glm::vec3(min.x, min.y, min.z), color);
        
        // Top face
        addLine(glm::vec3(min.x, max.y, min.z), glm::vec3(max.x, max.y, min.z), color);
        addLine(glm::vec3(max.x, max.y, min.z), glm::vec3(max.x, max.y, max.z), color);
        addLine(glm::vec3(max.x, max.y, max.z), glm::vec3(min.x, max.y, max.z), color);
        addLine(glm::vec3(min.x, max.y, max.z), glm::vec3(min.x, max.y, min.z), color);
        
        // Vertical edges
        addLine(glm::vec3(min.x, min.y, min.z), glm::vec3(min.x, max.y, min.z), color);
        addLine(glm::vec3(max.x, min.y, min.z), glm::vec3(max.x, max.y, min.z), color);
        addLine(glm::vec3(max.x, min.y, max.z), glm::vec3(max.x, max.y, max.z), color);
        addLine(glm::vec3(min.x, min.y, max.z), glm::vec3(min.x, max.y, max.z), color);
      }
      
      /**
       * @brief Add coordinate axes
       */
      void addAxes(const glm::vec3& origin = glm::vec3(0.0f), float length = 1.0f)
      {
        addLine(origin, origin + glm::vec3(length, 0.0f, 0.0f), glm::vec3(1.0f, 0.0f, 0.0f)); // X - Red
        addLine(origin, origin + glm::vec3(0.0f, length, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Y - Green
        addLine(origin, origin + glm::vec3(0.0f, 0.0f, length), glm::vec3(0.0f, 0.0f, 1.0f)); // Z - Blue
      }
      
      /**
       * @brief Clear all debug lines for the next frame
       */
      void clear()
      {
        lines.clear();
      }
      
      /**
       * @brief Get all lines to render
       */
      const std::vector<DebugLine>& getLines() const { return lines; }
      
      /**
       * @brief Check if there are lines to render
       */
      bool hasLines() const { return !lines.empty(); }
      
    private:
      std::vector<DebugLine> lines;
    };
    
  } // namespace Rendering
} // namespace WildCore_Engine