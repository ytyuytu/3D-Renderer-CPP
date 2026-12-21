#include "vulkan/vulkan_context.h"
#include <set>
#include <iostream>

namespace {
const std::vector<const char*> DEVICE_EXTENSIONS = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };
}

void VulkanContext::initialize(GLFWwindow* window) {
    createInstance();
    createSurface(window);
    choosePhysicalDevice();
    createLogicalDevice();
}

void VulkanContext::createInstance() {
    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "GeometryLab2";
    app.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    app.pEngineName = "GeometryLab2 Vulkan Renderer";
    app.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    app.apiVersion = VK_API_VERSION_1_0;

    uint32_t count = 0;
    const char** extensions = glfwGetRequiredInstanceExtensions(&count);
    VkInstanceCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    info.pApplicationInfo = &app;
    info.enabledExtensionCount = count;
    info.ppEnabledExtensionNames = extensions;

    if (vkCreateInstance(&info, nullptr, &instance) != VK_SUCCESS)
        throw std::runtime_error("Не удалось создать Vulkan instance");
}

void VulkanContext::createSurface(GLFWwindow* window) {
    if (glfwCreateWindowSurface(instance, window, nullptr, &surface) != VK_SUCCESS)
        throw std::runtime_error("Не удалось создать Vulkan surface");
}

bool VulkanContext::findQueueFamilies(VkPhysicalDevice candidate, uint32_t& graphics, uint32_t& present) const {
    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(candidate, &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(candidate, &count, families.data());
    bool hasGraphics = false, hasPresent = false;
    for (uint32_t i = 0; i < count; ++i) {
        if (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) { graphics = i; hasGraphics = true; }
        VkBool32 supported = VK_FALSE;
        vkGetPhysicalDeviceSurfaceSupportKHR(candidate, i, surface, &supported);
        if (supported) { present = i; hasPresent = true; }
    }
    return hasGraphics && hasPresent;
}

bool VulkanContext::supportsDevice(VkPhysicalDevice candidate) const {
    uint32_t graphics = 0, present = 0;
    if (!findQueueFamilies(candidate, graphics, present)) return false;
    uint32_t count = 0;
    vkEnumerateDeviceExtensionProperties(candidate, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> extensions(count);
    vkEnumerateDeviceExtensionProperties(candidate, nullptr, &count, extensions.data());
    for (const char* required : DEVICE_EXTENSIONS) {
        bool found = false;
        for (const auto& extension : extensions)
            if (std::string(extension.extensionName) == required) found = true;
        if (!found) return false;
    }
    uint32_t formatCount = 0, modeCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(candidate, surface, &formatCount, nullptr);
    vkGetPhysicalDeviceSurfacePresentModesKHR(candidate, surface, &modeCount, nullptr);
    return formatCount > 0 && modeCount > 0;
}

void VulkanContext::choosePhysicalDevice() {
    uint32_t count = 0;
    vkEnumeratePhysicalDevices(instance, &count, nullptr);
    if (!count) throw std::runtime_error("Vulkan-совместимая видеокарта не найдена");
    std::vector<VkPhysicalDevice> devices(count);
    vkEnumeratePhysicalDevices(instance, &count, devices.data());
    for (VkPhysicalDevice candidate : devices) {
        if (supportsDevice(candidate)) {
            physicalDevice = candidate;
            findQueueFamilies(candidate, graphicsFamily, presentFamily);
            VkPhysicalDeviceProperties properties{};
            vkGetPhysicalDeviceProperties(candidate, &properties);
            std::cout << "Vulkan GPU: " << properties.deviceName << '\n';
            return;
        }
    }
    throw std::runtime_error("Нет видеокарты с поддержкой graphics, present и swapchain");
}

void VulkanContext::createLogicalDevice() {
    std::set<uint32_t> uniqueFamilies = { graphicsFamily, presentFamily };
    float priority = 1.0f;
    std::vector<VkDeviceQueueCreateInfo> queues;
    for (uint32_t family : uniqueFamilies) {
        VkDeviceQueueCreateInfo queue{};
        queue.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queue.queueFamilyIndex = family;
        queue.queueCount = 1;
        queue.pQueuePriorities = &priority;
        queues.push_back(queue);
    }
    VkPhysicalDeviceFeatures features{};
    VkDeviceCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    info.queueCreateInfoCount = static_cast<uint32_t>(queues.size());
    info.pQueueCreateInfos = queues.data();
    info.pEnabledFeatures = &features;
    info.enabledExtensionCount = static_cast<uint32_t>(DEVICE_EXTENSIONS.size());
    info.ppEnabledExtensionNames = DEVICE_EXTENSIONS.data();
    if (vkCreateDevice(physicalDevice, &info, nullptr, &device) != VK_SUCCESS)
        throw std::runtime_error("Не удалось создать logical device");
    vkGetDeviceQueue(device, graphicsFamily, 0, &graphicsQueue);
    vkGetDeviceQueue(device, presentFamily, 0, &presentQueue);
}

uint32_t VulkanContext::findMemoryType(uint32_t filter, VkMemoryPropertyFlags properties) const {
    VkPhysicalDeviceMemoryProperties memoryProperties{};
    vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memoryProperties);
    for (uint32_t i = 0; i < memoryProperties.memoryTypeCount; ++i)
        if ((filter & (1u << i)) &&
            (memoryProperties.memoryTypes[i].propertyFlags & properties) == properties) return i;
    throw std::runtime_error("Не найден подходящий тип Vulkan memory");
}

void VulkanContext::cleanup() {
    if (device) vkDestroyDevice(device, nullptr);
    if (surface) vkDestroySurfaceKHR(instance, surface, nullptr);
    if (instance) vkDestroyInstance(instance, nullptr);
    device = VK_NULL_HANDLE; surface = VK_NULL_HANDLE; instance = VK_NULL_HANDLE;
}
