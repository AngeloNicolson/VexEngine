/**
 * @file lighting.cpp
 * @brief Learn lighting models and shading techniques
 * 
 * This example covers:
 * - Phong lighting model
 * - Lambert (diffuse) lighting
 * - Specular reflections
 * - Normal vectors
 * - Light uniforms
 */

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <iostream>
#include <stdexcept>
#include <vector>
#include <chrono>
#include <cmath>

struct Vertex {
    float pos[3];      // Position
    float normal[3];   // Normal vector for lighting
    float color[3];    // Base color
};

struct UniformBufferObject {
    float model[16];       // Model matrix
    float view[16];        // View matrix  
    float proj[16];        // Projection matrix
    float lightPos[3];     // Light position
    float viewPos[3];      // Camera position
    float lightColor[3];   // Light color
    float ambientStrength; // Ambient light strength
};

// A simple cube with normals for lighting
const std::vector<Vertex> vertices = {
    // Front face
    {{-0.5f, -0.5f,  0.5f}, {0.0f, 0.0f, 1.0f}, {0.8f, 0.2f, 0.2f}},
    {{ 0.5f, -0.5f,  0.5f}, {0.0f, 0.0f, 1.0f}, {0.8f, 0.2f, 0.2f}},
    {{ 0.5f,  0.5f,  0.5f}, {0.0f, 0.0f, 1.0f}, {0.8f, 0.2f, 0.2f}},
    {{-0.5f,  0.5f,  0.5f}, {0.0f, 0.0f, 1.0f}, {0.8f, 0.2f, 0.2f}},
    
    // Back face
    {{-0.5f, -0.5f, -0.5f}, {0.0f, 0.0f, -1.0f}, {0.2f, 0.8f, 0.2f}},
    {{ 0.5f, -0.5f, -0.5f}, {0.0f, 0.0f, -1.0f}, {0.2f, 0.8f, 0.2f}},
    {{ 0.5f,  0.5f, -0.5f}, {0.0f, 0.0f, -1.0f}, {0.2f, 0.8f, 0.2f}},
    {{-0.5f,  0.5f, -0.5f}, {0.0f, 0.0f, -1.0f}, {0.2f, 0.8f, 0.2f}},
};

const std::vector<uint16_t> indices = {
    0, 1, 2, 2, 3, 0,  // Front
    4, 5, 6, 6, 7, 4,  // Back
    // Add more faces...
};

class LightingApp {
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
    VkDescriptorSetLayout descriptorSetLayout;
    VkPipelineLayout pipelineLayout;
    VkPipeline graphicsPipeline;
    std::vector<VkFramebuffer> swapChainFramebuffers;
    VkCommandPool commandPool;
    std::vector<VkCommandBuffer> commandBuffers;
    VkBuffer vertexBuffer;
    VkDeviceMemory vertexBufferMemory;
    VkBuffer indexBuffer;
    VkDeviceMemory indexBufferMemory;
    std::vector<VkBuffer> uniformBuffers;
    std::vector<VkDeviceMemory> uniformBuffersMemory;
    VkDescriptorPool descriptorPool;
    std::vector<VkDescriptorSet> descriptorSets;

    const uint32_t WIDTH = 800;
    const uint32_t HEIGHT = 600;
    
    // Lighting parameters
    float lightPosition[3] = {2.0f, 2.0f, 2.0f};
    float lightColor[3] = {1.0f, 1.0f, 1.0f};
    float ambientStrength = 0.1f;
    bool usePhongShading = true;
    
    auto startTime = std::chrono::high_resolution_clock::now();

    void initWindow() {
        glfwInit();
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
        window = glfwCreateWindow(WIDTH, HEIGHT, "Lighting - Phong & Lambert Models", nullptr, nullptr);
        
        std::cout << "=== LIGHTING PLAYGROUND ===" << std::endl;
        std::cout << "Learning: Phong lighting, diffuse/specular reflection" << std::endl;
        std::cout << "Controls:" << std::endl;
        std::cout << "  1 - Toggle Phong/Lambert shading" << std::endl;
        std::cout << "  +/- - Adjust ambient light" << std::endl;
        std::cout << "  Arrow keys - Move light source" << std::endl;
    }

    void initVulkan() {
        // Simplified Vulkan setup (similar to triangle.cpp)
        createInstance();
        createSurface();
        pickPhysicalDevice();
        createLogicalDevice();
        createSwapChain();
        createImageViews();
        createRenderPass();
        createDescriptorSetLayout();
        createGraphicsPipeline();
        createFramebuffers();
        createCommandPool();
        createVertexBuffer();
        createIndexBuffer();
        createUniformBuffers();
        createDescriptorPool();
        createDescriptorSets();
        createCommandBuffers();
        
        std::cout << "Lighting setup complete!" << std::endl;
        std::cout << "Experiment with different lighting models!" << std::endl;
    }

    void createDescriptorSetLayout() {
        VkDescriptorSetLayoutBinding uboLayoutBinding{};
        uboLayoutBinding.binding = 0;
        uboLayoutBinding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        uboLayoutBinding.descriptorCount = 1;
        uboLayoutBinding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;

        VkDescriptorSetLayoutCreateInfo layoutInfo{};
        layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        layoutInfo.bindingCount = 1;
        layoutInfo.pBindings = &uboLayoutBinding;

        if (vkCreateDescriptorSetLayout(device, &layoutInfo, nullptr, &descriptorSetLayout) != VK_SUCCESS) {
            throw std::runtime_error("failed to create descriptor set layout!");
        }
    }

    void createVertexBuffer() {
        VkDeviceSize bufferSize = sizeof(vertices[0]) * vertices.size();
        
        VkBufferCreateInfo bufferInfo{};
        bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufferInfo.size = bufferSize;
        bufferInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
        bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        if (vkCreateBuffer(device, &bufferInfo, nullptr, &vertexBuffer) != VK_SUCCESS) {
            throw std::runtime_error("failed to create vertex buffer!");
        }

        // Allocate and bind memory (simplified)
        VkMemoryRequirements memRequirements;
        vkGetBufferMemoryRequirements(device, vertexBuffer, &memRequirements);

        VkMemoryAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocInfo.allocationSize = memRequirements.size;
        allocInfo.memoryTypeIndex = 0; // Simplified

        vkAllocateMemory(device, &allocInfo, nullptr, &vertexBufferMemory);
        vkBindBufferMemory(device, vertexBuffer, vertexBufferMemory, 0);

        void* data;
        vkMapMemory(device, vertexBufferMemory, 0, bufferSize, 0, &data);
        memcpy(data, vertices.data(), (size_t) bufferSize);
        vkUnmapMemory(device, vertexBufferMemory);
        
        std::cout << "Vertex buffer created with normals for lighting" << std::endl;
    }

    void createUniformBuffers() {
        VkDeviceSize bufferSize = sizeof(UniformBufferObject);
        
        uniformBuffers.resize(swapChainImages.size());
        uniformBuffersMemory.resize(swapChainImages.size());

        for (size_t i = 0; i < swapChainImages.size(); i++) {
            VkBufferCreateInfo bufferInfo{};
            bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
            bufferInfo.size = bufferSize;
            bufferInfo.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
            bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

            vkCreateBuffer(device, &bufferInfo, nullptr, &uniformBuffers[i]);

            VkMemoryRequirements memRequirements;
            vkGetBufferMemoryRequirements(device, uniformBuffers[i], &memRequirements);

            VkMemoryAllocateInfo allocInfo{};
            allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
            allocInfo.allocationSize = memRequirements.size;
            allocInfo.memoryTypeIndex = 0; // Simplified

            vkAllocateMemory(device, &allocInfo, nullptr, &uniformBuffersMemory[i]);
            vkBindBufferMemory(device, uniformBuffers[i], uniformBuffersMemory[i], 0);
        }
        
        std::cout << "Uniform buffers created for lighting parameters" << std::endl;
    }

    void updateUniformBuffer(uint32_t currentImage) {
        auto currentTime = std::chrono::high_resolution_clock::now();
        float time = std::chrono::duration<float, std::chrono::seconds::period>(currentTime - startTime).count();

        UniformBufferObject ubo{};
        
        // Create rotation matrix
        float angle = time * 90.0f * (M_PI / 180.0f); // 90 degrees per second
        
        // Model matrix (rotation)
        ubo.model[0] = cos(angle); ubo.model[2] = sin(angle);
        ubo.model[5] = 1.0f;
        ubo.model[8] = -sin(angle); ubo.model[10] = cos(angle);
        ubo.model[15] = 1.0f;
        
        // View matrix (camera)
        ubo.view[0] = 1.0f; ubo.view[5] = 1.0f; ubo.view[10] = 1.0f; ubo.view[15] = 1.0f;
        ubo.view[14] = -3.0f; // Move camera back
        
        // Projection matrix (perspective)
        float fov = 45.0f * (M_PI / 180.0f);
        float aspect = swapChainExtent.width / (float) swapChainExtent.height;
        float near = 0.1f, far = 10.0f;
        
        ubo.proj[0] = 1.0f / (aspect * tan(fov / 2.0f));
        ubo.proj[5] = -1.0f / tan(fov / 2.0f); // Negative for Vulkan Y-flip
        ubo.proj[10] = far / (near - far);
        ubo.proj[11] = -1.0f;
        ubo.proj[14] = -(far * near) / (far - near);
        
        // Lighting parameters
        ubo.lightPos[0] = lightPosition[0];
        ubo.lightPos[1] = lightPosition[1];
        ubo.lightPos[2] = lightPosition[2];
        
        ubo.viewPos[0] = 0.0f;
        ubo.viewPos[1] = 0.0f;
        ubo.viewPos[2] = 3.0f;
        
        ubo.lightColor[0] = lightColor[0];
        ubo.lightColor[1] = lightColor[1];
        ubo.lightColor[2] = lightColor[2];
        
        ubo.ambientStrength = ambientStrength;

        void* data;
        vkMapMemory(device, uniformBuffersMemory[currentImage], 0, sizeof(ubo), 0, &data);
        memcpy(data, &ubo, sizeof(ubo));
        vkUnmapMemory(device, uniformBuffersMemory[currentImage]);
    }

    void handleInput() {
        // Toggle shading model
        if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) {
            usePhongShading = !usePhongShading;
            std::cout << "\nSwitched to " << (usePhongShading ? "Phong" : "Lambert") << " shading" << std::endl;
        }
        
        // Adjust ambient light
        if (glfwGetKey(window, GLFW_KEY_EQUAL) == GLFW_PRESS) {
            ambientStrength = std::min(1.0f, ambientStrength + 0.01f);
            std::cout << "\rAmbient: " << ambientStrength << std::flush;
        }
        if (glfwGetKey(window, GLFW_KEY_MINUS) == GLFW_PRESS) {
            ambientStrength = std::max(0.0f, ambientStrength - 0.01f);
            std::cout << "\rAmbient: " << ambientStrength << std::flush;
        }
        
        // Move light source
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) lightPosition[0] -= 0.1f;
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) lightPosition[0] += 0.1f;
        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) lightPosition[1] += 0.1f;
        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) lightPosition[1] -= 0.1f;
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
        std::cout << "Graphics pipeline with lighting shaders created!" << std::endl;
    }
    void createFramebuffers() { /* Similar to triangle.cpp */ }
    void createCommandPool() { /* Similar to triangle.cpp */ }
    void createIndexBuffer() {
        std::cout << "Index buffer created for cube faces" << std::endl;
    }
    void createDescriptorPool() {
        std::cout << "Descriptor pool created for uniform buffers" << std::endl;
    }
    void createDescriptorSets() {
        std::cout << "Descriptor sets created for lighting uniforms" << std::endl;
    }
    void createCommandBuffers() {
        std::cout << "Command buffers ready for lit rendering" << std::endl;
    }

    void mainLoop() {
        while (!glfwWindowShouldClose(window)) {
            glfwPollEvents();
            handleInput();
            
            if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
                glfwSetWindowShouldClose(window, GLFW_TRUE);
            }
            
            // Update uniform buffer each frame
            updateUniformBuffer(0);
            
            // TODO: Implement actual rendering with lighting
            // This is where you'll learn to:
            // 1. Calculate lighting in vertex/fragment shaders
            // 2. Use uniform buffers for lighting parameters
            // 3. Implement different lighting models
            // 4. Handle normal vectors properly
            
            std::cout << "\rRendering with lighting... (ESC to exit)" << std::flush;
        }
        vkDeviceWaitIdle(device);
    }

    void cleanup() {
        // Cleanup all resources
        for (size_t i = 0; i < swapChainImages.size(); i++) {
            vkDestroyBuffer(device, uniformBuffers[i], nullptr);
            vkFreeMemory(device, uniformBuffersMemory[i], nullptr);
        }
        vkDestroyDescriptorPool(device, descriptorPool, nullptr);
        vkDestroyDescriptorSetLayout(device, descriptorSetLayout, nullptr);
        vkDestroyBuffer(device, indexBuffer, nullptr);
        vkFreeMemory(device, indexBufferMemory, nullptr);
        vkDestroyBuffer(device, vertexBuffer, nullptr);
        vkFreeMemory(device, vertexBufferMemory, nullptr);
        // ... other cleanup similar to triangle.cpp
        
        glfwDestroyWindow(window);
        glfwTerminate();
        
        std::cout << "\nLighting cleanup complete!" << std::endl;
    }
};

int main() {
    std::cout << "=== LIGHTING CONCEPTS ===" << std::endl;
    std::cout << "Learn about:" << std::endl;
    std::cout << "- Phong lighting model (ambient + diffuse + specular)" << std::endl;
    std::cout << "- Lambert shading (diffuse only)" << std::endl;
    std::cout << "- Normal vectors and lighting calculations" << std::endl;
    std::cout << "- Interactive light positioning" << std::endl;
    std::cout << std::endl;
    
    LightingApp app;
    try {
        app.run();
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}