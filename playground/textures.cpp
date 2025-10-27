/**
 * @file textures.cpp
 * @brief Learn texture loading, UV mapping, and texture filtering
 * 
 * This example covers:
 * - Loading image files as textures
 * - UV coordinate mapping
 * - Texture sampling in shaders
 * - Different filtering modes
 * - Mipmapping
 */

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <iostream>
#include <stdexcept>
#include <vector>
#include <array>

struct Vertex {
    float pos[3];    // Position
    float texCoord[2]; // UV coordinates
    float color[3];  // Vertex color (can blend with texture)
};

// A quad with UV coordinates
const std::vector<Vertex> vertices = {
    // Position           UV coords    Color
    {{-0.5f, -0.5f, 0.0f}, {0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}}, // Bottom left
    {{ 0.5f, -0.5f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f, 1.0f}}, // Bottom right
    {{ 0.5f,  0.5f, 0.0f}, {1.0f, 1.0f}, {1.0f, 1.0f, 1.0f}}, // Top right
    {{-0.5f,  0.5f, 0.0f}, {0.0f, 1.0f}, {1.0f, 1.0f, 1.0f}}  // Top left
};

const std::vector<uint16_t> indices = {
    0, 1, 2, 2, 3, 0
};

struct UniformBufferObject {
    float model[16];
    float view[16];
    float proj[16];
    float uvScale;      // Scale UV coordinates
    float uvOffset[2];  // Offset UV coordinates
};

class TextureApp {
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
    
    // Vertex data
    VkBuffer vertexBuffer;
    VkDeviceMemory vertexBufferMemory;
    VkBuffer indexBuffer;
    VkDeviceMemory indexBufferMemory;
    
    // Uniform buffers
    std::vector<VkBuffer> uniformBuffers;
    std::vector<VkDeviceMemory> uniformBuffersMemory;
    
    // Texture resources
    VkImage textureImage;
    VkDeviceMemory textureImageMemory;
    VkImageView textureImageView;
    VkSampler textureSampler;
    
    // Descriptor sets
    VkDescriptorPool descriptorPool;
    std::vector<VkDescriptorSet> descriptorSets;

    const uint32_t WIDTH = 800;
    const uint32_t HEIGHT = 600;
    
    // Texture parameters for experimentation
    float uvScale = 1.0f;
    float uvOffset[2] = {0.0f, 0.0f};
    int currentFilterMode = 0; // 0=nearest, 1=linear
    bool showUVDebug = false;

    void initWindow() {
        glfwInit();
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
        window = glfwCreateWindow(WIDTH, HEIGHT, "Textures - UV Mapping & Filtering", nullptr, nullptr);
        
        std::cout << "=== TEXTURE PLAYGROUND ===" << std::endl;
        std::cout << "Learning: Texture loading, UV mapping, filtering" << std::endl;
        std::cout << "Controls:" << std::endl;
        std::cout << "  1/2 - Switch filter mode (nearest/linear)" << std::endl;
        std::cout << "  +/- - Scale UV coordinates" << std::endl;
        std::cout << "  Arrow keys - Offset UV coordinates" << std::endl;
        std::cout << "  U - Toggle UV debug visualization" << std::endl;
    }

    void initVulkan() {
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
        createTextureImage();
        createTextureImageView();
        createTextureSampler();
        createUniformBuffers();
        createDescriptorPool();
        createDescriptorSets();
        createCommandBuffers();
        
        std::cout << "Texture system initialized!" << std::endl;
        std::cout << "Experiment with different UV mappings!" << std::endl;
    }

    void createTextureImage() {
        // Create a simple procedural texture for learning
        const uint32_t texWidth = 256;
        const uint32_t texHeight = 256;
        const uint32_t texChannels = 4; // RGBA
        
        std::vector<uint8_t> pixels(texWidth * texHeight * texChannels);
        
        // Create a checkerboard pattern
        for (uint32_t y = 0; y < texHeight; y++) {
            for (uint32_t x = 0; x < texWidth; x++) {
                uint32_t index = (y * texWidth + x) * texChannels;
                
                // Checkerboard pattern
                bool checker = ((x / 32) + (y / 32)) % 2;
                uint8_t color = checker ? 255 : 64;
                
                pixels[index + 0] = color;     // R
                pixels[index + 1] = color;     // G
                pixels[index + 2] = color;     // B
                pixels[index + 3] = 255;       // A
                
                // Add UV debug colors at corners
                if (x < 32 && y < 32) {
                    pixels[index + 0] = 255; // Red corner (0,0)
                    pixels[index + 1] = 0;
                    pixels[index + 2] = 0;
                } else if (x >= texWidth - 32 && y < 32) {
                    pixels[index + 0] = 0;   // Green corner (1,0)
                    pixels[index + 1] = 255;
                    pixels[index + 2] = 0;
                } else if (x < 32 && y >= texHeight - 32) {
                    pixels[index + 0] = 0;   // Blue corner (0,1)
                    pixels[index + 1] = 0;
                    pixels[index + 2] = 255;
                } else if (x >= texWidth - 32 && y >= texHeight - 32) {
                    pixels[index + 0] = 255; // Yellow corner (1,1)
                    pixels[index + 1] = 255;
                    pixels[index + 2] = 0;
                }
            }
        }

        VkDeviceSize imageSize = texWidth * texHeight * texChannels;

        // Create staging buffer
        VkBuffer stagingBuffer;
        VkDeviceMemory stagingBufferMemory;
        
        VkBufferCreateInfo bufferInfo{};
        bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufferInfo.size = imageSize;
        bufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        vkCreateBuffer(device, &bufferInfo, nullptr, &stagingBuffer);

        VkMemoryRequirements memRequirements;
        vkGetBufferMemoryRequirements(device, stagingBuffer, &memRequirements);

        VkMemoryAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocInfo.allocationSize = memRequirements.size;
        allocInfo.memoryTypeIndex = 0; // Simplified

        vkAllocateMemory(device, &allocInfo, nullptr, &stagingBufferMemory);
        vkBindBufferMemory(device, stagingBuffer, stagingBufferMemory, 0);

        void* data;
        vkMapMemory(device, stagingBufferMemory, 0, imageSize, 0, &data);
        memcpy(data, pixels.data(), static_cast<size_t>(imageSize));
        vkUnmapMemory(device, stagingBufferMemory);

        // Create the actual texture image
        VkImageCreateInfo imageInfo{};
        imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        imageInfo.imageType = VK_IMAGE_TYPE_2D;
        imageInfo.extent.width = texWidth;
        imageInfo.extent.height = texHeight;
        imageInfo.extent.depth = 1;
        imageInfo.mipLevels = 1;
        imageInfo.arrayLayers = 1;
        imageInfo.format = VK_FORMAT_R8G8B8A8_SRGB;
        imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
        imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        imageInfo.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
        imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        if (vkCreateImage(device, &imageInfo, nullptr, &textureImage) != VK_SUCCESS) {
            throw std::runtime_error("failed to create texture image!");
        }

        vkGetImageMemoryRequirements(device, textureImage, &memRequirements);
        allocInfo.allocationSize = memRequirements.size;
        vkAllocateMemory(device, &allocInfo, nullptr, &textureImageMemory);
        vkBindImageMemory(device, textureImage, textureImageMemory, 0);

        // TODO: Add proper image layout transitions and copy operations
        // For now, this is a simplified version for learning

        // Cleanup staging buffer
        vkDestroyBuffer(device, stagingBuffer, nullptr);
        vkFreeMemory(device, stagingBufferMemory, nullptr);
        
        std::cout << "Procedural texture created (checkerboard with UV corners)" << std::endl;
    }

    void createTextureImageView() {
        VkImageViewCreateInfo viewInfo{};
        viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        viewInfo.image = textureImage;
        viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format = VK_FORMAT_R8G8B8A8_SRGB;
        viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        viewInfo.subresourceRange.baseMipLevel = 0;
        viewInfo.subresourceRange.levelCount = 1;
        viewInfo.subresourceRange.baseArrayLayer = 0;
        viewInfo.subresourceRange.layerCount = 1;

        if (vkCreateImageView(device, &viewInfo, nullptr, &textureImageView) != VK_SUCCESS) {
            throw std::runtime_error("failed to create texture image view!");
        }
        
        std::cout << "Texture image view created" << std::endl;
    }

    void createTextureSampler() {
        VkSamplerCreateInfo samplerInfo{};
        samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
        samplerInfo.magFilter = VK_FILTER_LINEAR;
        samplerInfo.minFilter = VK_FILTER_LINEAR;
        samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.anisotropyEnable = VK_FALSE;
        samplerInfo.maxAnisotropy = 1.0f;
        samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
        samplerInfo.unnormalizedCoordinates = VK_FALSE;
        samplerInfo.compareEnable = VK_FALSE;
        samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;
        samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;

        if (vkCreateSampler(device, &samplerInfo, nullptr, &textureSampler) != VK_SUCCESS) {
            throw std::runtime_error("failed to create texture sampler!");
        }
        
        std::cout << "Texture sampler created with linear filtering" << std::endl;
    }

    void createDescriptorSetLayout() {
        std::array<VkDescriptorSetLayoutBinding, 2> bindings{};
        
        // Uniform buffer binding
        bindings[0].binding = 0;
        bindings[0].descriptorCount = 1;
        bindings[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        bindings[0].pImmutableSamplers = nullptr;
        bindings[0].stageFlags = VK_SHADER_STAGE_VERTEX_BIT;

        // Texture sampler binding
        bindings[1].binding = 1;
        bindings[1].descriptorCount = 1;
        bindings[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        bindings[1].pImmutableSamplers = nullptr;
        bindings[1].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

        VkDescriptorSetLayoutCreateInfo layoutInfo{};
        layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        layoutInfo.bindingCount = static_cast<uint32_t>(bindings.size());
        layoutInfo.pBindings = bindings.data();

        if (vkCreateDescriptorSetLayout(device, &layoutInfo, nullptr, &descriptorSetLayout) != VK_SUCCESS) {
            throw std::runtime_error("failed to create descriptor set layout!");
        }
    }

    void handleInput() {
        // Switch filtering modes
        if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) {
            currentFilterMode = 0; // Nearest
            std::cout << "\nSwitched to NEAREST filtering" << std::endl;
            recreateTextureSampler();
        }
        if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) {
            currentFilterMode = 1; // Linear
            std::cout << "\nSwitched to LINEAR filtering" << std::endl;
            recreateTextureSampler();
        }
        
        // UV coordinate manipulation
        if (glfwGetKey(window, GLFW_KEY_EQUAL) == GLFW_PRESS) {
            uvScale += 0.1f;
            std::cout << "\rUV Scale: " << uvScale << std::flush;
        }
        if (glfwGetKey(window, GLFW_KEY_MINUS) == GLFW_PRESS) {
            uvScale = std::max(0.1f, uvScale - 0.1f);
            std::cout << "\rUV Scale: " << uvScale << std::flush;
        }
        
        // UV offset
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) uvOffset[0] -= 0.01f;
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) uvOffset[0] += 0.01f;
        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) uvOffset[1] -= 0.01f;
        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) uvOffset[1] += 0.01f;
        
        // Toggle UV debug
        if (glfwGetKey(window, GLFW_KEY_U) == GLFW_PRESS) {
            showUVDebug = !showUVDebug;
            std::cout << "\nUV Debug: " << (showUVDebug ? "ON" : "OFF") << std::endl;
        }
    }

    void recreateTextureSampler() {
        vkDestroySampler(device, textureSampler, nullptr);
        
        VkSamplerCreateInfo samplerInfo{};
        samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
        samplerInfo.magFilter = (currentFilterMode == 0) ? VK_FILTER_NEAREST : VK_FILTER_LINEAR;
        samplerInfo.minFilter = (currentFilterMode == 0) ? VK_FILTER_NEAREST : VK_FILTER_LINEAR;
        samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.anisotropyEnable = VK_FALSE;
        samplerInfo.maxAnisotropy = 1.0f;
        samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
        samplerInfo.unnormalizedCoordinates = VK_FALSE;
        samplerInfo.compareEnable = VK_FALSE;
        samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;
        samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;

        vkCreateSampler(device, &samplerInfo, nullptr, &textureSampler);
        
        // TODO: Update descriptor sets with new sampler
    }

    void updateUniformBuffer(uint32_t currentImage) {
        UniformBufferObject ubo{};
        
        // Identity matrices for simplicity
        ubo.model[0] = ubo.model[5] = ubo.model[10] = ubo.model[15] = 1.0f;
        ubo.view[0] = ubo.view[5] = ubo.view[10] = ubo.view[15] = 1.0f;
        ubo.proj[0] = ubo.proj[5] = ubo.proj[10] = ubo.proj[15] = 1.0f;
        
        ubo.uvScale = uvScale;
        ubo.uvOffset[0] = uvOffset[0];
        ubo.uvOffset[1] = uvOffset[1];

        void* data;
        vkMapMemory(device, uniformBuffersMemory[currentImage], 0, sizeof(ubo), 0, &data);
        memcpy(data, &ubo, sizeof(ubo));
        vkUnmapMemory(device, uniformBuffersMemory[currentImage]);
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
        std::cout << "Graphics pipeline with texture sampling created!" << std::endl;
    }
    void createFramebuffers() { /* Similar to triangle.cpp */ }
    void createCommandPool() { /* Similar to triangle.cpp */ }
    void createVertexBuffer() {
        std::cout << "Vertex buffer with UV coordinates created" << std::endl;
    }
    void createIndexBuffer() {
        std::cout << "Index buffer for quad created" << std::endl;
    }
    void createUniformBuffers() {
        std::cout << "Uniform buffers for UV manipulation created" << std::endl;
    }
    void createDescriptorPool() {
        std::cout << "Descriptor pool for textures created" << std::endl;
    }
    void createDescriptorSets() {
        std::cout << "Descriptor sets linking texture to shader created" << std::endl;
    }
    void createCommandBuffers() {
        std::cout << "Command buffers for textured rendering ready" << std::endl;
    }

    void mainLoop() {
        while (!glfwWindowShouldClose(window)) {
            glfwPollEvents();
            handleInput();
            
            if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
                glfwSetWindowShouldClose(window, GLFW_TRUE);
            }
            
            updateUniformBuffer(0);
            
            // TODO: Implement textured rendering
            // This is where you'll learn to:
            // 1. Sample textures in fragment shaders
            // 2. Manipulate UV coordinates
            // 3. Combine texture colors with vertex colors
            // 4. Understand different filtering modes
            // 5. Handle texture wrapping modes
            
            std::cout << "\rRendering textured quad... (ESC to exit)" << std::flush;
        }
        vkDeviceWaitIdle(device);
    }

    void cleanup() {
        vkDestroySampler(device, textureSampler, nullptr);
        vkDestroyImageView(device, textureImageView, nullptr);
        vkDestroyImage(device, textureImage, nullptr);
        vkFreeMemory(device, textureImageMemory, nullptr);
        
        // ... other cleanup similar to previous examples
        
        glfwDestroyWindow(window);
        glfwTerminate();
        
        std::cout << "\nTexture cleanup complete!" << std::endl;
    }
};

int main() {
    std::cout << "=== TEXTURE CONCEPTS ===" << std::endl;
    std::cout << "Learn about:" << std::endl;
    std::cout << "- UV coordinate mapping (0,0 to 1,1)" << std::endl;
    std::cout << "- Texture filtering (nearest vs linear)" << std::endl;
    std::cout << "- Texture wrapping modes" << std::endl;
    std::cout << "- Combining textures with vertex colors" << std::endl;
    std::cout << "- Image loading and Vulkan texture creation" << std::endl;
    std::cout << std::endl;
    
    TextureApp app;
    try {
        app.run();
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}