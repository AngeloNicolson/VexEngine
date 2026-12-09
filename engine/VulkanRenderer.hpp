// Vulkan renderer renders to the window
#pragma once

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include "Utilities.hpp"

#include <algorithm>
#include <set>
#include <stdexcept>
#include <vector>

class VulkanRenderer
{
  public:
    VulkanRenderer();

    int init(GLFWwindow* newWindow);
    void cleanup();

    ~VulkanRenderer();

  private:
    GLFWwindow* window;

    // Vulkan Components
    // -- Main
    VkInstance instance;
    VkDebugUtilsMessengerEXT debugMessenger = VK_NULL_HANDLE;
    struct
    {
        VkPhysicalDevice physicalDevice;
        VkDevice logicalDevice;
    } mainDevice;
    VkQueue graphicsQueue;
    VkQueue presentationQueue;
    VkSurfaceKHR surface; // Swapchain displays(writes) images to the surface, and GLFW window will be reading images from the surface.
    VkSwapchainKHR swapchain;
    std::vector<SwapchainImage> swapchainImages;

    // -- Utilities
    VkFormat swapchainImageFormat;
    VkExtent2D swapchainExtent;

    // -------------------------------------
    // --------- Vulkan Functions ----------
    // -------------------------------------

    // - Create Functions
    void createInstance();
    void setupDebugMessenger();
    void populateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo);
    void createLogicalDevice();
    void createSurface();
    void createSwapChain();

    // Get functions
    void getPhysicalDevice();

    // -------------------------------------
    // --------- Support Functions ---------
    // -------------------------------------

    // -- Checker Functions
    bool checkInstanceExtensionSupport(std::vector<const char*>* checkExtensions);
    bool checkDeviceExtensionSupport(VkPhysicalDevice device);
    bool checkDeviceSuitable(VkPhysicalDevice device);
    bool checkValidationLayerSupport();

    // -- Getterer Functions
    QueueFamilyIndices getQueueFamilies(VkPhysicalDevice device);
    SwapChainDetails querrySwapChainDetails(VkPhysicalDevice device);

    // -- Chooser Functions
    VkSurfaceFormatKHR chooseBestSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& formats);
    VkPresentModeKHR chooseBestPresentationMode(const std::vector<VkPresentModeKHR> presentationModes);
    VkExtent2D chooseSwapExtent(const VkSurfaceCapabilitiesKHR& surfaceCapabilities);

    // -- Create Functions
    VkImageView createImageView(VkImage image, VkFormat format, VkImageAspectFlags aspectFlags);
};
