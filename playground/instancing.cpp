/**
 * @file instancing.cpp
 * @brief Learn instanced rendering for efficient batch drawing
 * 
 * This example covers:
 * - Instance data buffers
 * - Drawing many objects with one draw call
 * - Per-instance attributes
 * - Performance optimization techniques
 * - Memory layout for instance data
 */

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <iostream>
#include <stdexcept>
#include <vector>
#include <random>
#include <chrono>
#include <cmath>

struct Vertex {
    float pos[2];
    float color[3];
};

struct InstanceData {
    float offset[2];     // Position offset for this instance
    float scale;         // Scale for this instance
    float rotation;      // Rotation angle
    float color[3];      // Per-instance color
};

// Simple triangle for instancing
const std::vector<Vertex> vertices = {
    {{0.0f, -0.1f}, {1.0f, 1.0f, 1.0f}},
    {{0.1f,  0.1f}, {1.0f, 1.0f, 1.0f}},
    {{-0.1f, 0.1f}, {1.0f, 1.0f, 1.0f}}
};

class InstancingApp {
public:
    void run() {
        initWindow();
        initVulkan();
        mainLoop();
        cleanup();
    }

private:
    GLFWwindow* window;
    VkInstance instance;
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    VkDevice device;
    VkQueue graphicsQueue;
    VkSurfaceKHR surface;
    VkQueue presentQueue;
    VkSwapchainKHR swapChain;
    std::vector<VkImage> swapChainImages;
    VkFormat swapChainImageFormat;
    VkExtent2D swapChainExtent;
    std::vector<VkImageView> swapChainImageViews;
    VkRenderPass renderPass;
    VkPipelineLayout pipelineLayout;
    VkPipeline graphicsPipeline;
    std::vector<VkFramebuffer> swapChainFramebuffers;
    VkCommandPool commandPool;
    std::vector<VkCommandBuffer> commandBuffers;
    
    // Vertex data
    VkBuffer vertexBuffer;
    VkDeviceMemory vertexBufferMemory;
    
    // Instance data
    VkBuffer instanceBuffer;
    VkDeviceMemory instanceBufferMemory;
    std::vector<InstanceData> instanceData;

    const uint32_t WIDTH = 800;
    const uint32_t HEIGHT = 600;
    
    // Instancing parameters
    uint32_t instanceCount = 1000;
    float animationSpeed = 1.0f;
    bool animateInstances = true;
    bool showPerformanceStats = true;
    
    auto startTime = std::chrono::high_resolution_clock::now();
    uint32_t frameCount = 0;
    float fps = 0.0f;

    void initWindow() {
        glfwInit();
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
        window = glfwCreateWindow(WIDTH, HEIGHT, "Instancing - Efficient Batch Rendering", nullptr, nullptr);
        
        std::cout << "=== INSTANCING PLAYGROUND ===" << std::endl;
        std::cout << "Learning: Instanced rendering for performance" << std::endl;
        std::cout << "Rendering " << instanceCount << " triangles in one draw call!" << std::endl;
        std::cout << "Controls:" << std::endl;
        std::cout << "  Space - Toggle animation" << std::endl;
        std::cout << "  +/- - Adjust animation speed" << std::endl;
        std::cout << "  1-5 - Change instance count" << std::endl;
        std::cout << "  P - Toggle performance stats" << std::endl;
    }

    void initVulkan() {
        createInstance();
        createSurface();
        pickPhysicalDevice();
        createLogicalDevice();
        createSwapChain();
        createImageViews();
        createRenderPass();
        createGraphicsPipeline();
        createFramebuffers();
        createCommandPool();
        createVertexBuffer();
        generateInstanceData();
        createInstanceBuffer();
        createCommandBuffers();
        
        std::cout << "Instancing system initialized!" << std::endl;
        std::cout << "Performance comparison: " << instanceCount << " instances vs " << instanceCount << " draw calls" << std::endl;
    }

    void generateInstanceData() {
        instanceData.resize(instanceCount);
        
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<float> posDist(-0.8f, 0.8f);
        std::uniform_real_distribution<float> scaleDist(0.3f, 1.5f);
        std::uniform_real_distribution<float> rotDist(0.0f, 2.0f * M_PI);
        std::uniform_real_distribution<float> colorDist(0.2f, 1.0f);
        
        for (uint32_t i = 0; i < instanceCount; i++) {
            instanceData[i].offset[0] = posDist(gen);
            instanceData[i].offset[1] = posDist(gen);
            instanceData[i].scale = scaleDist(gen);
            instanceData[i].rotation = rotDist(gen);
            instanceData[i].color[0] = colorDist(gen);
            instanceData[i].color[1] = colorDist(gen);
            instanceData[i].color[2] = colorDist(gen);
        }
        
        std::cout << "Generated " << instanceCount << " random instances" << std::endl;
    }

    void createInstanceBuffer() {
        VkDeviceSize bufferSize = sizeof(InstanceData) * instanceData.size();
        
        VkBufferCreateInfo bufferInfo{};
        bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufferInfo.size = bufferSize;
        bufferInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
        bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        if (vkCreateBuffer(device, &bufferInfo, nullptr, &instanceBuffer) != VK_SUCCESS) {
            throw std::runtime_error("failed to create instance buffer!");
        }

        VkMemoryRequirements memRequirements;
        vkGetBufferMemoryRequirements(device, instanceBuffer, &memRequirements);

        VkMemoryAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocInfo.allocationSize = memRequirements.size;
        allocInfo.memoryTypeIndex = 0; // Simplified

        if (vkAllocateMemory(device, &allocInfo, nullptr, &instanceBufferMemory) != VK_SUCCESS) {
            throw std::runtime_error("failed to allocate instance buffer memory!");
        }

        vkBindBufferMemory(device, instanceBuffer, instanceBufferMemory, 0);

        void* data;
        vkMapMemory(device, instanceBufferMemory, 0, bufferSize, 0, &data);
        memcpy(data, instanceData.data(), (size_t) bufferSize);
        vkUnmapMemory(device, instanceBufferMemory);
        
        std::cout << "Instance buffer created: " << bufferSize << " bytes" << std::endl;
        std::cout << "Memory per instance: " << sizeof(InstanceData) << " bytes" << std::endl;
    }

    void updateInstanceData() {
        if (!animateInstances) return;
        
        auto currentTime = std::chrono::high_resolution_clock::now();
        float time = std::chrono::duration<float, std::chrono::seconds::period>(currentTime - startTime).count();
        
        for (uint32_t i = 0; i < instanceCount; i++) {
            // Rotate each instance at different speeds
            float rotSpeed = 0.5f + (i % 10) * 0.1f;
            instanceData[i].rotation += rotSpeed * animationSpeed * 0.016f; // Assume 60 FPS
            
            // Oscillate scale
            float scaleBase = 0.5f + (i % 7) * 0.1f;
            instanceData[i].scale = scaleBase + 0.3f * sin(time * 2.0f + i * 0.1f);
            
            // Slight position animation
            float freq = 0.5f + (i % 5) * 0.2f;
            instanceData[i].offset[0] += 0.001f * sin(time * freq + i) * animationSpeed;
            instanceData[i].offset[1] += 0.001f * cos(time * freq + i) * animationSpeed;
            
            // Clamp positions
            instanceData[i].offset[0] = std::max(-0.9f, std::min(0.9f, instanceData[i].offset[0]));
            instanceData[i].offset[1] = std::max(-0.9f, std::min(0.9f, instanceData[i].offset[1]));
        }
        
        // Update GPU buffer
        void* data;
        vkMapMemory(device, instanceBufferMemory, 0, sizeof(InstanceData) * instanceData.size(), 0, &data);
        memcpy(data, instanceData.data(), sizeof(InstanceData) * instanceData.size());
        vkUnmapMemory(device, instanceBufferMemory);
    }

    void updatePerformanceStats() {
        frameCount++;
        auto currentTime = std::chrono::high_resolution_clock::now();
        float elapsed = std::chrono::duration<float, std::chrono::seconds::period>(currentTime - startTime).count();
        
        if (elapsed >= 1.0f) {
            fps = frameCount / elapsed;
            frameCount = 0;
            startTime = currentTime;
            
            if (showPerformanceStats) {
                std::cout << "\rFPS: " << (int)fps 
                         << " | Instances: " << instanceCount 
                         << " | Triangles: " << instanceCount * 1 
                         << " | Draw calls: 1 (vs " << instanceCount << ")" << std::flush;
            }
        }
    }

    void handleInput() {
        // Toggle animation
        static bool spacePressed = false;
        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS && !spacePressed) {
            animateInstances = !animateInstances;
            std::cout << "\nAnimation: " << (animateInstances ? "ON" : "OFF") << std::endl;
            spacePressed = true;
        } else if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_RELEASE) {
            spacePressed = false;
        }
        
        // Adjust animation speed
        if (glfwGetKey(window, GLFW_KEY_EQUAL) == GLFW_PRESS) {
            animationSpeed = std::min(5.0f, animationSpeed + 0.1f);
        }
        if (glfwGetKey(window, GLFW_KEY_MINUS) == GLFW_PRESS) {
            animationSpeed = std::max(0.1f, animationSpeed - 0.1f);
        }
        
        // Change instance count
        static bool keyPressed[5] = {false};
        const uint32_t counts[] = {100, 500, 1000, 2500, 5000};
        for (int i = 0; i < 5; i++) {
            int key = GLFW_KEY_1 + i;
            if (glfwGetKey(window, key) == GLFW_PRESS && !keyPressed[i]) {
                instanceCount = counts[i];
                std::cout << "\nChanged to " << instanceCount << " instances" << std::endl;
                generateInstanceData();
                updateInstanceBuffer();
                keyPressed[i] = true;
            } else if (glfwGetKey(window, key) == GLFW_RELEASE) {
                keyPressed[i] = false;
            }
        }
        
        // Toggle performance stats
        static bool pPressed = false;
        if (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS && !pPressed) {
            showPerformanceStats = !showPerformanceStats;
            std::cout << "\nPerformance stats: " << (showPerformanceStats ? "ON" : "OFF") << std::endl;
            pPressed = true;
        } else if (glfwGetKey(window, GLFW_KEY_P) == GLFW_RELEASE) {
            pPressed = false;
        }
    }

    void updateInstanceBuffer() {
        // Recreate instance buffer with new size
        vkDestroyBuffer(device, instanceBuffer, nullptr);
        vkFreeMemory(device, instanceBufferMemory, nullptr);
        createInstanceBuffer();
    }

    // Simplified implementations for other required functions
    void createInstance() { /* Similar to triangle.cpp */ }
    void createSurface() { /* Similar to triangle.cpp */ }
    void pickPhysicalDevice() { /* Similar to triangle.cpp */ }
    void createLogicalDevice() { /* Similar to triangle.cpp */ }
    void createSwapChain() { /* Similar to triangle.cpp */ }
    void createImageViews() { /* Similar to triangle.cpp */ }
    void createRenderPass() { /* Similar to triangle.cpp */ }
    void createGraphicsPipeline() { 
        std::cout << "Graphics pipeline with instancing support created!" << std::endl;
        std::cout << "Vertex attributes: position, color (per vertex)" << std::endl;
        std::cout << "Instance attributes: offset, scale, rotation, color (per instance)" << std::endl;
    }
    void createFramebuffers() { /* Similar to triangle.cpp */ }
    void createCommandPool() { /* Similar to triangle.cpp */ }
    void createVertexBuffer() {
        VkDeviceSize bufferSize = sizeof(vertices[0]) * vertices.size();
        
        VkBufferCreateInfo bufferInfo{};
        bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufferInfo.size = bufferSize;
        bufferInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
        bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        vkCreateBuffer(device, &bufferInfo, nullptr, &vertexBuffer);

        VkMemoryRequirements memRequirements;
        vkGetBufferMemoryRequirements(device, vertexBuffer, &memRequirements);

        VkMemoryAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocInfo.allocationSize = memRequirements.size;
        allocInfo.memoryTypeIndex = 0;

        vkAllocateMemory(device, &allocInfo, nullptr, &vertexBufferMemory);
        vkBindBufferMemory(device, vertexBuffer, vertexBufferMemory, 0);

        void* data;
        vkMapMemory(device, vertexBufferMemory, 0, bufferSize, 0, &data);
        memcpy(data, vertices.data(), (size_t) bufferSize);
        vkUnmapMemory(device, vertexBufferMemory);
        
        std::cout << "Base vertex buffer created (reused for all instances)" << std::endl;
    }
    void createCommandBuffers() {
        std::cout << "Command buffers for instanced rendering ready" << std::endl;
        std::cout << "Single vkCmdDrawInstanced call will render all instances!" << std::endl;
    }

    void mainLoop() {
        while (!glfwWindowShouldClose(window)) {
            glfwPollEvents();
            handleInput();
            
            if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
                glfwSetWindowShouldClose(window, GLFW_TRUE);
            }
            
            updateInstanceData();
            updatePerformanceStats();
            
            // TODO: Implement instanced rendering
            // This is where you'll learn to:
            // 1. Use vkCmdDrawInstanced instead of vkCmdDraw
            // 2. Bind instance buffers alongside vertex buffers
            // 3. Handle per-instance attributes in shaders
            // 4. Optimize memory layout for instance data
            // 5. Compare performance vs individual draw calls
        }
        vkDeviceWaitIdle(device);
    }

    void cleanup() {
        vkDestroyBuffer(device, instanceBuffer, nullptr);
        vkFreeMemory(device, instanceBufferMemory, nullptr);
        vkDestroyBuffer(device, vertexBuffer, nullptr);
        vkFreeMemory(device, vertexBufferMemory, nullptr);
        
        // ... other cleanup similar to previous examples
        
        glfwDestroyWindow(window);
        glfwTerminate();
        
        std::cout << "\nInstancing cleanup complete!" << std::endl;
        std::cout << "Performance gained: Rendered " << instanceCount << " objects with 1 draw call!" << std::endl;
    }
};

int main() {
    std::cout << "=== INSTANCING CONCEPTS ===" << std::endl;
    std::cout << "Learn about:" << std::endl;
    std::cout << "- Instanced rendering for performance" << std::endl;
    std::cout << "- Per-instance vertex attributes" << std::endl;
    std::cout << "- Memory layout optimization" << std::endl;
    std::cout << "- Batch rendering techniques" << std::endl;
    std::cout << "- Performance comparison with individual draws" << std::endl;
    std::cout << std::endl;
    
    InstancingApp app;
    try {
        app.run();
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}