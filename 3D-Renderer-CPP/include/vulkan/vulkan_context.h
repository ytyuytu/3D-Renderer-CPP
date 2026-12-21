#ifndef VULKAN_CONTEXT_H
#define VULKAN_CONTEXT_H

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <vector>
#include <stdexcept>

class VulkanContext {
public:
    void initialize(GLFWwindow* window);
    void cleanup();

    VkInstance instance = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkQueue graphicsQueue = VK_NULL_HANDLE;
    VkQueue presentQueue = VK_NULL_HANDLE;
    uint32_t graphicsFamily = 0;
    uint32_t presentFamily = 0;

    uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties) const;

private:
    void createInstance();
    void createSurface(GLFWwindow* window);
    void choosePhysicalDevice();
    void createLogicalDevice();
    bool supportsDevice(VkPhysicalDevice candidate) const;
    bool findQueueFamilies(VkPhysicalDevice candidate, uint32_t& graphics, uint32_t& present) const;
};

#endif
