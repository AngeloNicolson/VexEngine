#pragma once

#include "platform/window.hpp"

#include <vector>

namespace GameEngine::Graphics
{

/**
 * @brief Details about swap chain support for a physical device.
 */
struct SwapChainSupportDetails
{
    VkSurfaceCapabilitiesKHR capabilities;        ///< Surface capabilities
    std::vector<VkSurfaceFormatKHR> formats;      ///< Available surface formats
    std::vector<VkPresentModeKHR> presentModes;   ///< Available present modes
};

/**
 * @brief Indices of queue families on a physical device.
 */
struct QueueFamilyIndices
{
    uint32_t graphicsFamily;                ///< Index of graphics queue family
    uint32_t presentFamily;                 ///< Index of present queue family
    bool graphicsFamilyHasValue = false;    ///< Whether graphics family was found
    bool presentFamilyHasValue = false;     ///< Whether present family was found

    /// @brief Checks if all required queue families were found.
    bool isComplete() { return graphicsFamilyHasValue && presentFamilyHasValue; }
};

/**
 * @brief Manages the Vulkan device and related resources.
 *
 * Handles Vulkan instance creation, physical device selection, logical device
 * creation, and provides utility functions for buffer and image operations.
 */
class VulkanDevice
{
  public:
#ifdef NDEBUG
    const bool enableValidationLayers = false;
#else
    const bool enableValidationLayers = true;  ///< Enable validation in debug builds
#endif

    /**
     * @brief Creates a Vulkan device for the given window.
     * @param window Reference to the window to create a surface for.
     */
    VulkanDevice(Platform::VulkanWindow& window);

    ~VulkanDevice();

    // Not copyable or movable
    VulkanDevice(const VulkanDevice&) = delete;
    VulkanDevice operator=(const VulkanDevice&) = delete;
    VulkanDevice(VulkanDevice&&) = delete;
    VulkanDevice& operator=(VulkanDevice&&) = delete;

    /// @brief Gets the command pool for allocating command buffers.
    VkCommandPool getCommandPool() { return commandPool; }

    /// @brief Gets the logical device handle.
    VkDevice device() { return device_; }

    /// @brief Gets the Vulkan instance handle.
    VkInstance getInstance() { return instance; }

    /// @brief Gets the physical device handle.
    VkPhysicalDevice getPhysicalDevice() { return physicalDevice; }

    /// @brief Gets the window surface handle.
    VkSurfaceKHR surface() { return surface_; }

    /// @brief Gets the graphics queue handle.
    VkQueue graphicsQueue() { return graphicsQueue_; }

    /// @brief Gets the present queue handle.
    VkQueue presentQueue() { return presentQueue_; }

    /// @brief Gets swap chain support details for the physical device.
    SwapChainSupportDetails getSwapChainSupport() { return querySwapChainSupport(physicalDevice); }

    /**
     * @brief Finds a suitable memory type for allocation.
     * @param typeFilter Bitmask of acceptable memory types.
     * @param properties Required memory properties.
     * @return Index of a suitable memory type.
     */
    uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties);

    /// @brief Gets queue family indices for the physical device.
    QueueFamilyIndices findPhysicalQueueFamilies() { return findQueueFamilies(physicalDevice); }

    /**
     * @brief Finds a supported format from a list of candidates.
     * @param candidates List of formats to check.
     * @param tiling The image tiling mode.
     * @param features Required format features.
     * @return A supported VkFormat.
     */
    VkFormat findSupportedFormat(const std::vector<VkFormat>& candidates, VkImageTiling tiling,
                                 VkFormatFeatureFlags features);

    /**
     * @brief Creates a Vulkan buffer with specified size, usage, and memory properties.
     * @param size Size of the buffer in bytes.
     * @param usage Vulkan buffer usage flags (e.g., VK_BUFFER_USAGE_VERTEX_BUFFER_BIT).
     * @param properties Vulkan memory property flags (e.g., VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT).
     * @param buffer Reference to the created Vulkan buffer handle.
     * @param bufferMemory Reference to the allocated Vulkan device memory for the buffer.
     */
    void createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties,
                      VkBuffer& buffer, VkDeviceMemory& bufferMemory);

    /**
     * @brief Begins a single-time-use Vulkan command buffer for one-off operations.
     * @return The allocated VkCommandBuffer handle.
     */
    VkCommandBuffer beginSingleTimeCommands();

    /**
     * @brief Ends and submits a single-time-use Vulkan command buffer.
     * @param commandBuffer The VkCommandBuffer to end and submit.
     */
    void endSingleTimeCommands(VkCommandBuffer commandBuffer);

    /**
     * @brief Copies data from a source Vulkan buffer to a destination buffer.
     * @param srcBuffer The source VkBuffer to copy from.
     * @param dstBuffer The destination VkBuffer to copy to.
     * @param size Size of the data to copy in bytes.
     */
    void copyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size);

    /**
     * @brief Copies data from a Vulkan buffer to a Vulkan image.
     * @param buffer The source VkBuffer containing the data.
     * @param image The destination VkImage to copy to.
     * @param width Width of the image in pixels.
     * @param height Height of the image in pixels.
     * @param layerCount Number of layers in the image.
     */
    void copyBufferToImage(VkBuffer buffer, VkImage image, uint32_t width, uint32_t height,
                           uint32_t layerCount);

    /**
     * @brief Creates a Vulkan image with the specified creation info and memory properties.
     * @param imageInfo Vulkan image creation info structure.
     * @param properties Vulkan memory property flags (e.g., VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT).
     * @param image Reference to the created VkImage handle.
     * @param imageMemory Reference to the allocated Vulkan device memory for the image.
     */
    void createImageWithInfo(const VkImageCreateInfo& imageInfo, VkMemoryPropertyFlags properties,
                             VkImage& image, VkDeviceMemory& imageMemory);

    VkPhysicalDeviceProperties properties;  ///< Properties of the physical device

  private:
    void createInstance();
    void setupDebugMessenger();
    void createSurface();
    void pickPhysicalDevice();
    void createLogicalDevice();
    void createCommandPool();

    bool isDeviceSuitable(VkPhysicalDevice device);
    std::vector<const char*> getRequiredExtensions();
    bool checkValidationLayerSupport();
    QueueFamilyIndices findQueueFamilies(VkPhysicalDevice device);
    void populateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo);
    void hasGflwRequiredInstanceExtensions();
    bool checkDeviceExtensionSupport(VkPhysicalDevice device);
    SwapChainSupportDetails querySwapChainSupport(VkPhysicalDevice device);

    VkInstance instance;                              ///< Vulkan instance
    VkDebugUtilsMessengerEXT debugMessenger;          ///< Debug messenger for validation
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE; ///< Physical GPU device
    GameEngine::Platform::VulkanWindow& window;       ///< Reference to the window
    VkCommandPool commandPool;                        ///< Command pool for command buffers

    VkDevice device_;         ///< Logical device
    VkSurfaceKHR surface_;    ///< Window surface
    VkQueue graphicsQueue_;   ///< Graphics queue
    VkQueue presentQueue_;    ///< Present queue

    const std::vector<const char*> validationLayers = {"VK_LAYER_KHRONOS_validation"};
    const std::vector<const char*> deviceExtensions = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
};

} // namespace GameEngine::Graphics
