#include <vulkan/vulkan.h>
#include <iostream>
#include <vector>
#include <string>

void enumeratePhysicalDeviceExtensions(VkPhysicalDevice physicalDevice) {
    uint32_t extensionCount = 0;
    
    // Get the number of available extensions
    vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extensionCount, nullptr);
    
    if (extensionCount == 0) {
        std::cout << "No device extensions available.\n";
        return;
    }
    
    // Allocate array for extension properties
    std::vector<VkExtensionProperties> extensions(extensionCount);
    
    // Get the actual extension properties
    vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extensionCount, extensions.data());
    
    std::cout << "Available device extensions (" << extensionCount << "):\n";
    std::cout << "----------------------------------------\n";
    
    for (const auto& extension : extensions) {
        std::cout << "Name: " << extension.extensionName << "\n";
        std::cout << "Version: " << extension.specVersion << "\n";
        std::cout << "----------------------------------------\n";
    }
}

int main() {
    // Initialize Vulkan instance
    VkApplicationInfo appInfo{};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "Device Extensions Playground";
    appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.pEngineName = "WildCore";
    appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.apiVersion = VK_API_VERSION_1_0;
    
    VkInstanceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &appInfo;
    
    VkInstance instance;
    if (vkCreateInstance(&createInfo, nullptr, &instance) != VK_SUCCESS) {
        std::cerr << "Failed to create Vulkan instance!\n";
        return -1;
    }
    
    // Enumerate physical devices
    uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);
    
    if (deviceCount == 0) {
        std::cerr << "No physical devices with Vulkan support found!\n";
        vkDestroyInstance(instance, nullptr);
        return -1;
    }
    
    std::vector<VkPhysicalDevice> devices(deviceCount);
    vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data());
    
    // Enumerate extensions for each physical device
    for (uint32_t i = 0; i < deviceCount; i++) {
        VkPhysicalDeviceProperties deviceProperties;
        vkGetPhysicalDeviceProperties(devices[i], &deviceProperties);
        
        std::cout << "\n=== Device " << i << ": " << deviceProperties.deviceName << " ===\n";
        enumeratePhysicalDeviceExtensions(devices[i]);
    }
    
    // Cleanup
    vkDestroyInstance(instance, nullptr);
    
    return 0;
}