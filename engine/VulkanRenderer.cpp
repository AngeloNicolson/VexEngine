#include "VulkanRenderer.hpp"

VulkanRenderer::VulkanRenderer() : window(nullptr), instance(VK_NULL_HANDLE) {}

int VulkanRenderer::init(GLFWwindow* newWindow)
{
    window = newWindow;

    try
    {
        createInstance();
    }
    catch (const std::runtime_error& e)
    {
        printf("VulkanRenderer::init failed to create Vulkan Instance: %s\n", e.what());
        return EXIT_FAILURE;
    }

    return 0;
}

VulkanRenderer::~VulkanRenderer() {}

void VulkanRenderer::createInstance()
{
    /* Vulkan wants us to create a struct, define all data then pass that struct across to the
     * creation function (VkCreateInstance) for creating an instance)*/
    VkInstanceCreateInfo createInfo = {};
    // We dont know what type of VkinstanceCreatInfo we are passing across so and C++ is no real
    // inflection, so we use s.Type so we can reference it and lookit up at a later date.
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
}
