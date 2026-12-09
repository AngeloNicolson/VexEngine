#pragma once

#include <vector>
#include <vulkan/vulkan.hpp>

// This is going to be the validation layers we want to enable
const std::vector<const char*> validationLayers = {"VK_LAYER_KHRONOS_validation"};
// This is going to be the device extensions we want to pass into the creation of logical device
const std::vector<const char*> deviceExtensions = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};

#ifdef NDEBUG
const bool enableValidationLayers = false;
#else
const bool enableValidationLayers = true;
#endif

// Indices (locations) of Queue families (if they exist at all)
struct QueueFamilyIndices
{
    int graphicsFamily = -1;     // Location of graphics queue family
    int presentationFamily = -1; // Location of presentaion queue family

    // Check if queue families are valid
    bool isValid() { return graphicsFamily >= 0 && presentationFamily >= 0; }
};

struct SwapChainDetails
{
    VkSurfaceCapabilitiesKHR surfaceCapabilities;    // Surface properties, e.g. image size/extent
    std::vector<VkSurfaceFormatKHR> formats;         // Surface image formats e.g. RGBA and bit size of each color
    std::vector<VkPresentModeKHR> presentationModes; // How images should be presented to screen
};

struct SwapchainImage
{
    VkImage image;
    VkImageView imageView;
};
