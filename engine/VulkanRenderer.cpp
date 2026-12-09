#include "VulkanRenderer.hpp"
#include "Utilities.hpp"
#include <cstring>
#include <vulkan/vulkan_core.h>

// Called by the validation layer whenever it has a message for us
static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
                                                    VkDebugUtilsMessageTypeFlagsEXT messageType,
                                                    const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData, void* pUserData)
{
    fprintf(stderr, "validation layer: %s\n", pCallbackData->pMessage);
    return VK_FALSE; // don't abort the Vulkan call that triggered this
}

// Extension functions aren't linked in, so these helpers look up their address and call them
VkResult CreateDebugUtilsMessengerEXT(VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo,
                                      const VkAllocationCallbacks* pAllocator, VkDebugUtilsMessengerEXT* pDebugMessenger)
{
    auto func = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT");
    if (func != nullptr) { return func(instance, pCreateInfo, pAllocator, pDebugMessenger); }
    else
    {
        return VK_ERROR_EXTENSION_NOT_PRESENT;
    }
}

void DestroyDebugUtilsMessengerEXT(VkInstance instance, VkDebugUtilsMessengerEXT debugMessenger, const VkAllocationCallbacks* pAllocator)
{
    auto func = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT");
    if (func != nullptr) { func(instance, debugMessenger, pAllocator); }
}

VulkanRenderer::VulkanRenderer() : window(nullptr), instance(VK_NULL_HANDLE) {}

int VulkanRenderer::init(GLFWwindow* newWindow)
{
    window = newWindow;

    try
    {
        // Make sure they are in this order, logical device relies on physical device already existing.
        createSwapChain();
        createInstance();
        setupDebugMessenger();
        createSurface();
        getPhysicalDevice();
        createLogicalDevice();
    }
    catch (const std::runtime_error& e)
    {
        printf("VulkanRenderer::init failed to create Vulkan Instance: %s\n", e.what());
        return EXIT_FAILURE;
    }

    return 0;
}

void VulkanRenderer::cleanup()
{
    // Destroy in reverse order of creation
    for (auto image : swapchainImages)
    {
        vkDestroyImageView(mainDevice.logicalDevice, image.imageView, nullptr);
    }
    vkDestroySwapchainKHR(mainDevice.logicalDevice, swapchain, nullptr);
    vkDestroySurfaceKHR(instance, surface, nullptr);
    vkDestroyDevice(mainDevice.logicalDevice, nullptr);

    if (enableValidationLayers) { DestroyDebugUtilsMessengerEXT(instance, debugMessenger, nullptr); }

    vkDestroyInstance(instance, nullptr);
};

VulkanRenderer::~VulkanRenderer() {};

void VulkanRenderer::createInstance()
{
    // Check if validations layers is avaible and activated
    if (enableValidationLayers && !checkValidationLayerSupport())
    {
        throw std::runtime_error("Validation layers requested, but not available");
    }

    /* Vulkan wants us to create a struct, define all data then pass that struct across to the
     * creation function (VkCreateInstance) for creating an instance)*/

    // Information about the application itself
    // Most of the settings here are for developer convienience.
    VkApplicationInfo appInfo = {};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO; // I need to remember this is defining what
                                                        // the type the VkApplicationInfo is.

    appInfo.pApplicationName = "Vulkan Renderer";          // Custom application Name
    appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0); // Custom application Version
    appInfo.pEngineName = "No Engine";                     // Custom Engine name
    appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);      // Custome engine version
    appInfo.apiVersion = VK_API_VERSION_1_0;

    // TODO, Vulkan validation Layers needs to be put here to check if the validaton layers are activeaed for the instance
    VkInstanceCreateInfo createInfo = {};

    // We dont know what type of VkinstanceCreatInfo we are passing across so and C++ is no real
    // inflection, so we use s.Type so we can reference it and lookit up at a later date.
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &appInfo;

    if (enableValidationLayers)
    {
        createInfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());
        createInfo.ppEnabledLayerNames = validationLayers.data();
    };

    // Create List to Hold instance extensions
    std::vector<const char*> instanceExtensions = std::vector<const char*>();

    // Setup the extensions the instance will use.
    uint32_t glfwExtensionCount = 0; // GLFW may require several extensions
    const char** glfwExtensions;     // Extensions passed as an array of c-strings, so need the pointer
    // (the array) to pointer (c-string)

    // Get GLFW Required Extentions (GLFW manages instance creation)
    glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

    // Add GLFW extensions to list of extenstions
    for (size_t i = 0; i < glfwExtensionCount; i++)
    {
        instanceExtensions.push_back(glfwExtensions[i]);
    }

    // Debug utils extension lets us register our own message callback
    if (enableValidationLayers) { instanceExtensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME); }

    // Check Instance Extensions supported
    if (!checkInstanceExtensionSupport(&instanceExtensions))
    {
        throw std::runtime_error("Vulkan Renderer: Vulkan Instance failed to find the required GLFW extensions");
    }

    // Setting up extensions to be used by instance (We can specify a list of extensions)
    // We need to find out how many extensions are required
    // Then we need to allocate memory for the amount of extensions we need
    // Then we need to call vkEnumerateInstanceExtensionProperties to)

    createInfo.enabledExtensionCount = static_cast<uint32_t>(instanceExtensions.size());
    createInfo.ppEnabledExtensionNames = instanceExtensions.data();

    // Create instance
    VkResult result = vkCreateInstance(&createInfo, nullptr, &instance);

    if (result != VK_SUCCESS) { throw std::runtime_error("Failed to create a vulkan instance"); }
}

void VulkanRenderer::populateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo)
{
    createInfo = {};
    createInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    createInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                                 VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    createInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                             VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    createInfo.pfnUserCallback = debugCallback;
    createInfo.pUserData = nullptr; // Optional
}

void VulkanRenderer::setupDebugMessenger()
{
    if (!enableValidationLayers) { return; }

    VkDebugUtilsMessengerCreateInfoEXT createInfo;
    populateDebugMessengerCreateInfo(createInfo);

    if (CreateDebugUtilsMessengerEXT(instance, &createInfo, nullptr, &debugMessenger) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to set up debug messenger!");
    }
}

void VulkanRenderer::createLogicalDevice()
{
    // Get the queue family indices for the chosen physical device
    QueueFamilyIndices indices = getQueueFamilies(mainDevice.physicalDevice);

    // Vector for queue creation information, and set for family indices.
    std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
    std::set<int> queueFamilyIndices = {indices.graphicsFamily, indices.presentationFamily};

    // Queues the logical device needs to create and the info to do so
    for (int queueFamilyIndex : queueFamilyIndices)
    {
        VkDeviceQueueCreateInfo queueCreateInfo = {};
        queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queueCreateInfo.queueFamilyIndex = queueFamilyIndex; // The index of the family to create a queue from
        queueCreateInfo.queueCount = 1;                      // Number of queues to create
        float priority = 1.0f;
        queueCreateInfo.pQueuePriorities =
            &priority; // This is the priority and lets vulkan know what priority this takes over other queues

        queueCreateInfos.push_back(queueCreateInfo);
    }
    // Information to create logical device (sometimes called device)
    VkDeviceCreateInfo deviceCreateInfo = {};
    deviceCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    deviceCreateInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size()); // Number of queue create infos
    deviceCreateInfo.pQueueCreateInfos = queueCreateInfos.data(); //List of queue create infos so device can create required queues
    deviceCreateInfo.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size()); // Number of logical device extensions.
    // Not to be confused with instance extensions, the device doesnt care about GLFW, only the instance does.
    deviceCreateInfo.ppEnabledExtensionNames = deviceExtensions.data(); // List of enabled logical device extensions (list of strings).

    // Physical Features the Logical device will be using
    VkPhysicalDeviceFeatures deviceFeatures = {};

    deviceCreateInfo.pEnabledFeatures = &deviceFeatures; // Physical device features Logical device will use.

    // This is going to create our device (for this physical device, using this information, nullptr, and store the value in our logical device)
    VkResult result = vkCreateDevice(mainDevice.physicalDevice, &deviceCreateInfo, nullptr, &mainDevice.logicalDevice);
    if (result != VK_SUCCESS) { throw std::runtime_error("Failed to create a logical device"); }

    // Queues are created at the same time as the device...
    // So we want handle to the queues.
    vkGetDeviceQueue(mainDevice.logicalDevice, indices.graphicsFamily, 0, &graphicsQueue);

    vkGetDeviceQueue(mainDevice.logicalDevice, indices.presentationFamily, 0, &presentationQueue);
}

void VulkanRenderer::createSurface()
{
    // Creates Surface (GLFW wrapper which creates a surface create info struct, runs create surface function, returns the result)
    VkResult result = glfwCreateWindowSurface(instance, window, nullptr, &surface);

    if (result != VK_SUCCESS) { throw std::runtime_error("Failed to create a Surface"); }
}

void VulkanRenderer::createSwapChain()
{
    // Querry SwapChain details so we can pick bes settings
    SwapChainDetails swapchainDetails = querrySwapChainDetails(mainDevice.physicalDevice);

    // Find optimal values for our swapchain
    VkSurfaceFormatKHR surfaceFormat = chooseBestSurfaceFormat(swapchainDetails.formats);
    VkPresentModeKHR presentMode = chooseBestPresentationMode(swapchainDetails.presentationModes);
    VkExtent2D extent = chooseSwapExtent(swapchainDetails.surfaceCapabilities);

    // How many images are in the swapchain? get one more than minimum to allow tripple buffering
    uint32_t imageCount = swapchainDetails.surfaceCapabilities.minImageCount + 1;

    // If imageCount higher than max image count then clamp down to max
    // If zero, then limitless
    if (swapchainDetails.surfaceCapabilities.maxImageCount > 0 && imageCount > swapchainDetails.surfaceCapabilities.maxImageCount)
    {
        imageCount = swapchainDetails.surfaceCapabilities.maxImageCount;
    }

    // TODO: use cpp-20 initializer list instead of the below
    // Creation Information for swap chain
    VkSwapchainCreateInfoKHR swapchainCreateInfo = {};
    swapchainCreateInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    swapchainCreateInfo.surface = surface;
    swapchainCreateInfo.imageFormat = surfaceFormat.format;                                   // Swapchain format
    swapchainCreateInfo.imageColorSpace = surfaceFormat.colorSpace;                           // Swapchain image color space
    swapchainCreateInfo.presentMode = presentMode;                                            // Swapchain presentation mode
    swapchainCreateInfo.imageExtent = extent;                                                 // Swapchain image extents
    swapchainCreateInfo.minImageCount = imageCount;                                           // Minimum images in swapchain
    swapchainCreateInfo.imageArrayLayers = 1;                                                 // Number of layers for each image in chain
    swapchainCreateInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;                     // What attachments images will be used as
    swapchainCreateInfo.preTransform = swapchainDetails.surfaceCapabilities.currentTransform; // Transform to perform on swapchain images
    swapchainCreateInfo.compositeAlpha =
        VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; // How to handle blending images with external graphics (e.g other windows)
    swapchainCreateInfo.clipped = VK_TRUE; // Wheather to clip parts of image not in view

    // Get Queue family indices
    QueueFamilyIndices indices = getQueueFamilies(mainDevice.physicalDevice); // TODO: Should really be storing the Indices somewhere

    // If Graphics and Presentation families are different, then swapchain must let images be shared between families
    if (indices.graphicsFamily != indices.presentationFamily)
    {
        uint32_t queueFamilyIndices[] = {(uint32_t)indices.graphicsFamily, (uint32_t)indices.presentationFamily};

        swapchainCreateInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT; // Image Share handling
        swapchainCreateInfo.queueFamilyIndexCount = 2;                     // Number of queues to share images between
        swapchainCreateInfo.pQueueFamilyIndices = queueFamilyIndices;      // Array of queues to share between
    }
    else
    {
        swapchainCreateInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        swapchainCreateInfo.queueFamilyIndexCount = 0;
        swapchainCreateInfo.pQueueFamilyIndices = nullptr;
    }

    // If old swapchain destroyed and this one replaces it, then link old one to quickly hand over responsibilities
    swapchainCreateInfo.oldSwapchain = VK_NULL_HANDLE;

    // Create swapchain
    VkResult result = vkCreateSwapchainKHR(mainDevice.logicalDevice, &swapchainCreateInfo, nullptr, &swapchain);

    if (result != VK_SUCCESS) { throw std::runtime_error("Failed to create a swapchain"); }

    //Store for later reference
    swapchainImageFormat = surfaceFormat.format;
    swapchainExtent = extent;

    // Get swapchain images (First count then values)
    uint32_t swapchainImageCount = 0;
    vkGetSwapchainImagesKHR(mainDevice.logicalDevice, swapchain, &swapchainImageCount, nullptr);
    std::vector<VkImage> images(swapchainImageCount);
    vkGetSwapchainImagesKHR(mainDevice.logicalDevice, swapchain, &swapchainImageCount, images.data());

    // Copy images across
    for (VkImage image : images)
    {
        // Store the image handle
        SwapchainImage swapchainImage = {};
        swapchainImage.image = image;
        swapchainImage.imageView = createImageView(image, swapchainImageFormat, VK_IMAGE_ASPECT_COLOR_BIT);

        // Add to swapchain image list
        swapchainImages.push_back(swapchainImage);
    }
}

void VulkanRenderer::getPhysicalDevice()
{
    // Enumerating over physical devices that VkInstance can access.
    uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);

    // If no devices available then none support vulkan
    if (deviceCount == 0) { throw std::runtime_error("No vulkan compatable devices found"); }

    // Get list of physical devices.
    std::vector<VkPhysicalDevice> deviceList(deviceCount);
    vkEnumeratePhysicalDevices(instance, &deviceCount, deviceList.data());

    for (const auto& device : deviceList)
    {
        if (checkDeviceSuitable(device))
        {
            mainDevice.physicalDevice = device;
            break;
        }
    }
}

bool VulkanRenderer::checkInstanceExtensionSupport(std::vector<const char*>* checkExtensions)
{
    // Need to get number of extensions to creat array of correct size to hold extensions
    uint32_t extensionCount = 0;
    vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, nullptr);

    // Create a list of VkExtensionProperties using count
    std::vector<VkExtensionProperties> extensions(extensionCount);
    vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, extensions.data());

    // Check if given extensions are in the list of available extensions
    for (const auto& checkExtension : *checkExtensions)
    {
        bool hasExtension = false;
        for (const auto& extension : extensions)
        {
            if (strcmp(checkExtension, extension.extensionName) == 0)
            {
                hasExtension = true;
                break;
            }

            if (!hasExtension) { return false; }
        }
    }
    return true;
}

bool VulkanRenderer::checkDeviceExtensionSupport(VkPhysicalDevice device)
{
    // Get device extension count to create array of extensions to query
    uint32_t extensionCount = 0;
    vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, nullptr);

    // If no extensions found, return failure
    if (extensionCount == 0) { return false; }

    // Populate list of extensions. Note: We are querying all extensions for the device here, not the instance
    std::vector<VkExtensionProperties> extensions(extensionCount);
    vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, extensions.data());

    // Check for extension
    for (const auto& deviceExtension : deviceExtensions)
    {
        bool hasExtension = false;
        for (const auto& extension : extensions)
        {
            if (strcmp(deviceExtension, extension.extensionName) == 0)
            {
                hasExtension = true;
                break;
            }
            if (!hasExtension) { return false; }
        }
    }

    return false;
}

bool VulkanRenderer::checkValidationLayerSupport()
{
    uint32_t layerCount = 0;
    vkEnumerateInstanceLayerProperties(&layerCount, nullptr);

    std::vector<VkLayerProperties> availableLayers(layerCount);
    vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data());

    for (const char* layerName : validationLayers)
    {
        bool layerFound = false;

        for (const auto& layerProperties : availableLayers)
        {
            if (strcmp(layerName, layerProperties.layerName) == 0)
            {
                layerFound = true;
                break;
            }
        }

        if (!layerFound) { return false; }
    };
    return true;
};

bool VulkanRenderer::checkDeviceSuitable(VkPhysicalDevice device)
{
    /*
    // Information about the device itself, (ID, name, type, vendor, etc)
    VkPhysicalDeviceProperties deviceProperties;
    vkGetPhysicalDeviceProperties(device, &deviceProperties);

    // Information about what the device can do, (geo shader, tesselation shader, wide lines, etc);
    VkPhysicalDeviceFeatures deviceFeatures;
    vkGetPhysicalDeviceFeatures(device, &deviceFeatures);
    */

    QueueFamilyIndices indices = getQueueFamilies(device);

    bool extensionsSupported = checkDeviceExtensionSupport(device);

    bool swapchainIsValid = false;

    if (extensionsSupported)
    {
        SwapChainDetails swapchainSupport = querrySwapChainDetails(device);
        swapchainIsValid = !swapchainSupport.formats.empty() && !swapchainSupport.presentationModes.empty();
    }

    return indices.isValid() && extensionsSupported && swapchainIsValid;
    ;
};

QueueFamilyIndices VulkanRenderer::getQueueFamilies(VkPhysicalDevice device)
{
    QueueFamilyIndices indices;

    // get all queue family property info for the given device
    uint32_t queueFamilyCount = 0;

    // 1: How many queue families does this physical device support?
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);

    // 2: We knwo how much it supports, lets make a list of that size.
    std::vector<VkQueueFamilyProperties> queueFamilyList(queueFamilyCount);
    // 3: ask for a list of thos queue families and pass it into queueFamiliesList.
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, queueFamilyList.data());

    // Go through each queue family and check if it has at least one of the required types of queue
    int i = 0;
    for (const auto& queueFamily : queueFamilyList)
    {
        // First check if it has at least one graphics queue.
        // Queue can be multiple types defined through bitfield. Need to bitwise AND with VK_QUEUE_*_BIT to check if it has required type.
        if (queueFamily.queueCount > 0 && queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT)
        {
            indices.graphicsFamily = i; // If queue Family is valid then get index
        }

        // Check if family supports presentation
        VkBool32 presentationSupport = false;
        vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &presentationSupport);

        // Check if queue family is presentation ( can be both graphics and presentation)
        if (queueFamily.queueCount > 0 && presentationSupport) { indices.presentationFamily = i; }

        // Check if queue family vertices are in a valid state. Stop searching if so.
        if (indices.isValid()) { break; }
        i++;
    }

    return indices;
}

SwapChainDetails VulkanRenderer::querrySwapChainDetails(VkPhysicalDevice device)
{
    SwapChainDetails swapchainDetails;

    // -- Capabilities --
    //  Get Surface capabilities for the given surface  on the given physical device
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface, &swapchainDetails.surfaceCapabilities);

    // -- Formats --
    uint32_t formatCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, nullptr);

    // iIf format returned get list of formats
    if (formatCount != 0)
    {
        swapchainDetails.formats.resize(formatCount);
        vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, swapchainDetails.formats.data());
    }

    // -- Presentation Modes --
    uint32_t presentationCount = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentationCount, nullptr);

    if (presentationCount != 0)
    {
        swapchainDetails.presentationModes.resize(presentationCount);
        vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentationCount, swapchainDetails.presentationModes.data());
    }

    return swapchainDetails;
}

// Best Format is subjective but ours will be:
//Format        :       VK_FORMAT_R8G8B8A8_UNORM
//ColorSpace    :       VK_COLOR_SPACE_SRGB_NONLINEAR_KHR
VkSurfaceFormatKHR VulkanRenderer::chooseBestSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& formats)
{
    // TODO: Write out algorithim to find the most optimal combinations and rank them

    // If only one formate is available and is undefined, then this means ALL formats are available (No restrictions)
    if (formats.size() == 1 && formats[0].format == VK_FORMAT_UNDEFINED)
    {
        return {VK_FORMAT_R8G8B8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR};
    }

    // If restricted, search for optimal format
    for (const auto& format : formats)
    {
        if ((format.format == VK_FORMAT_R8G8B8A8_UNORM || format.format == VK_FORMAT_B8G8R8A8_UNORM) &&
            format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
        {
            return format;
        }
    }

    // If cant find optimal format then return first format
    return formats[0];
}

VkPresentModeKHR VulkanRenderer::chooseBestPresentationMode(const std::vector<VkPresentModeKHR> presentationModes)
{
    // Look for mailbox presentation mode
    for (const auto& presentationMode : presentationModes)
    {
        if (presentationMode == VK_PRESENT_MODE_MAILBOX_KHR) { return presentationMode; }
    }

    // If cant find mailbox, use FIFO asvulkan spec says
    return VK_PRESENT_MODE_FIFO_KHR;
}

VkExtent2D VulkanRenderer::chooseSwapExtent(const VkSurfaceCapabilitiesKHR& surfaceCapabilities)
{
    // If current extent is at numeric limits, then extent can vary.Otherwise is is the size off  the window
    if (surfaceCapabilities.currentExtent.width != std::numeric_limits<uint32_t>::max()) { return surfaceCapabilities.currentExtent; }
    else
    {
        // If value can vary  then need to set manually.

        // Get Window size
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);

        // Create new extent using Window size
        VkExtent2D newExtent = {};
        newExtent.width = static_cast<uint32_t>(width);
        newExtent.height = static_cast<uint32_t>(height);

        // Surface also defines max and min height and width, so will need to clamp values.
        newExtent.width =
            std::max(surfaceCapabilities.minImageExtent.width, std::min(surfaceCapabilities.maxImageExtent.width, newExtent.width));
        newExtent.height =
            std::max(surfaceCapabilities.minImageExtent.height, std::min(surfaceCapabilities.maxImageExtent.height, newExtent.height));

        return newExtent;
    };
}

VkImageView VulkanRenderer::createImageView(VkImage image, VkFormat format, VkImageAspectFlags aspectFlags)
{
    VkImageViewCreateInfo viewCreateInfo = {};
    viewCreateInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewCreateInfo.image = image;                                // Image to create view for
    viewCreateInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;             // Type of image e.g. 2d, 3d cube
    viewCreateInfo.format = format;                              // format of image data
    viewCreateInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY; // Allows remapping of rgba components to other values
    viewCreateInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
    viewCreateInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
    viewCreateInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;

    // Subresources allow the view to view only a part of the image
    viewCreateInfo.subresourceRange.aspectMask = aspectFlags; // Which aspect of image to view
    viewCreateInfo.subresourceRange.baseMipLevel = 0;         // Start mipmap level to view from
    viewCreateInfo.subresourceRange.levelCount = 1;           // Number ov mipmap levels to view
    viewCreateInfo.subresourceRange.baseArrayLayer = 0;       // Start array level to view from
    viewCreateInfo.subresourceRange.layerCount = 1;           // Number of array levels to view

    // Create Image View and return it
    VkImageView imageView;
    VkResult result = vkCreateImageView(mainDevice.logicalDevice, &viewCreateInfo, nullptr, &imageView);

    if (result != VK_SUCCESS) { throw std::runtime_error("Failed to create image view!"); }

    return imageView;
}
