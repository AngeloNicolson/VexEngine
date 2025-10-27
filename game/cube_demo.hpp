/**
 * @file cube_demo.hpp
 * @brief Cube demo game using WildCore_Engine
 */

#pragma once

#include <memory>

namespace WildCore_Engine
{
  namespace Core
  {
    class Engine;
  }
}

namespace CubeDemo
{
    /**
     * @class Application
     * @brief Demo application showing 1000 rotating cubes
     * 
     * This demo creates a 10x10x10 grid of colored cubes to demonstrate
     * the engine's capability to handle many entities efficiently with
     * instanced rendering.
     */
    class Application
    {
    public:
      Application();
      ~Application();
      
      // Delete copy constructors
      Application(const Application&) = delete;
      Application& operator=(const Application&) = delete;
      
      /**
       * @brief Run the cube demo
       * Creates 1000 cubes and runs the render loop
       */
      void run();
      
    private:
      std::unique_ptr<WildCore_Engine::Core::Engine> engine;
    };
    
} // namespace CubeDemo