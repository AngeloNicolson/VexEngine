/**
 * @file application.hpp
 * @brief Application entry point and bootstrap for VexEngine
 * @author Angelo Nicolson
 * @date 2024
 */

#pragma once

#include <memory>

namespace VexEngine
{
  namespace Core
  {
    class Engine;
    
    /**
     * @class Application
     * @brief Main application class that bootstraps the engine
     * 
     * This class serves as the entry point for VexEngine. It creates
     * the Engine instance and manages the main game loop. The current
     * implementation creates a 10x10x10 grid of cubes (1000 total) 
     * for performance testing.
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
       * @brief Run the application
       * Initializes the engine, creates test entities, and runs the game loop
       */
      void run();
      
    private:
      std::unique_ptr<Engine> engine;
    };
    
  } // namespace Core
} // namespace VexEngine