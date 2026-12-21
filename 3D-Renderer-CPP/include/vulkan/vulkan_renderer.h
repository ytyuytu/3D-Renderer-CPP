#ifndef VULKAN_RENDERER_H
#define VULKAN_RENDERER_H

#include "vulkan_context.h"
#include "vulkan_buffer.h"
#include "vulkan_pipeline.h"
#include "mesh.hpp"
#include <array>
#include <vector>

class VulkanRenderer {
public:
    void run(const Mesh& mesh);
private:
    struct GpuVertex {
        float position[3];
        float normal[3];
    };
    struct UniformData {
        float mvp[16];
        float model[16];
        float lightPosition[4];
        float cameraPosition[4];
    };

    static constexpr int WIDTH = 1000;
    static constexpr int HEIGHT = 800;
    static constexpr int MAX_FRAMES_IN_FLIGHT = 2;

    GLFWwindow* window = nullptr;
    VulkanContext context;
    VulkanBuffer vertexBuffer;
    VulkanBuffer indexBuffer;
    VulkanBuffer uniformBuffer;
    VulkanPipeline graphicsPipeline;

    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    VkFormat swapchainFormat = VK_FORMAT_UNDEFINED;
    VkExtent2D swapchainExtent{};
    std::vector<VkImage> swapchainImages;
    std::vector<VkImageView> imageViews;
    VkRenderPass renderPass = VK_NULL_HANDLE;
    VkDescriptorSetLayout descriptorLayout = VK_NULL_HANDLE;
    VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
    VkDescriptorSet descriptorSet = VK_NULL_HANDLE;
    std::vector<VkFramebuffer> framebuffers;
    VkCommandPool commandPool = VK_NULL_HANDLE;
    std::vector<VkCommandBuffer> commandBuffers;
    VkImage depthImage = VK_NULL_HANDLE;
    VkDeviceMemory depthMemory = VK_NULL_HANDLE;
    VkImageView depthView = VK_NULL_HANDLE;
    std::array<VkSemaphore, MAX_FRAMES_IN_FLIGHT> imageAvailable{};
    std::array<VkSemaphore, MAX_FRAMES_IN_FLIGHT> renderFinished{};
    std::array<VkFence, MAX_FRAMES_IN_FLIGHT> inFlight{};
    size_t currentFrame = 0;
    uint32_t indexCount = 0;
    const Mesh* activeMesh = nullptr;

    void createWindow();
    void createSwapchain();
    void createImageViews();
    void createDepthResources();
    void createRenderPass();
    void createDescriptorResources();
    void createFramebuffers();
    void createCommandPool();
    void createCommandBuffers();
    void createSyncObjects();
    void createMeshBuffers(const Mesh& mesh);
    void updateUniformBuffer();
    void recordCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex);
    void drawFrame();
    void recreateSwapchain();
    VkFormat findDepthFormat() const;
    VkImageView createImageView(VkImage image, VkFormat format, VkImageAspectFlags aspect);
    void cleanupSwapchain();
    void cleanup();
};

#endif
