#ifndef VULKAN_PIPELINE_H
#define VULKAN_PIPELINE_H

#include "vulkan_context.h"
#include <string>

class VulkanPipeline {
public:
    void create(VulkanContext& context, VkRenderPass renderPass, VkExtent2D extent,
                const std::string& vertexShader, const std::string& fragmentShader,
                VkDescriptorSetLayout descriptorLayout);
    void destroy(VkDevice device);

    VkPipelineLayout layout = VK_NULL_HANDLE;
    VkPipeline pipeline = VK_NULL_HANDLE;

private:
    VkShaderModule createShaderModule(VkDevice device, const std::vector<char>& code);
    std::vector<char> readFile(const std::string& filename);
};

#endif
