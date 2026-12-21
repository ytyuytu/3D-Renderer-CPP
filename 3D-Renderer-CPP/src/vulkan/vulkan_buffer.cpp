#include "vulkan/vulkan_buffer.h"
#include <cstring>

void VulkanBuffer::create(VulkanContext& context, VkDeviceSize size, VkBufferUsageFlags usage,VkMemoryPropertyFlags properties) {
    owner = &context;
    bufferSize = size;
    VkBufferCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    info.size = size;
    info.usage = usage;
    info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (vkCreateBuffer(context.device, &info, nullptr, &buffer) != VK_SUCCESS)
        throw std::runtime_error("Не удалось создать Vulkan buffer");
    VkMemoryRequirements requirements{};
    vkGetBufferMemoryRequirements(context.device, buffer, &requirements);
    VkMemoryAllocateInfo allocation{};
    allocation.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocation.allocationSize = requirements.size;
    allocation.memoryTypeIndex = context.findMemoryType(requirements.memoryTypeBits, properties);
    if (vkAllocateMemory(context.device, &allocation, nullptr, &memory) != VK_SUCCESS)
        throw std::runtime_error("Не удалось выделить память для Vulkan buffer");
    vkBindBufferMemory(context.device, buffer, memory, 0);
}

void VulkanBuffer::upload(VulkanContext& context, const void* data, VkDeviceSize size) {
    if (size > bufferSize) throw std::runtime_error("Данные больше Vulkan buffer");
    void* mapped = nullptr;
    vkMapMemory(context.device, memory, 0, size, 0, &mapped);
    std::memcpy(mapped, data, static_cast<size_t>(size));
    vkUnmapMemory(context.device, memory);
}

void VulkanBuffer::destroy() {
    if (!owner || !owner->device) return;
    if (buffer) vkDestroyBuffer(owner->device, buffer, nullptr);
    if (memory) vkFreeMemory(owner->device, memory, nullptr);
    buffer = VK_NULL_HANDLE; memory = VK_NULL_HANDLE; bufferSize = 0;
}
