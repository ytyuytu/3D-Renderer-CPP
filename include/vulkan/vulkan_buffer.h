#ifndef VULKAN_BUFFER_H
#define VULKAN_BUFFER_H

#include "vulkan_context.h"

class VulkanBuffer {
public:
    void create(VulkanContext& context, VkDeviceSize size, VkBufferUsageFlags usage,
                VkMemoryPropertyFlags properties);
    void upload(VulkanContext& context, const void* data, VkDeviceSize size);
    void destroy();

    VkBuffer buffer = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkDeviceSize bufferSize = 0;

private:
    VulkanContext* owner = nullptr;
};

#endif
