#include "vulkan/vulkan_renderer.h"
#include "camera.hpp"
#include "matrix.hpp"
#include <algorithm>
#include <chrono>
#include <cstring>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
VkSurfaceFormatKHR chooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& formats) {
    for (const auto& f : formats)
        if (f.format == VK_FORMAT_B8G8R8A8_SRGB && f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) return f;
    return formats.front();
}
VkPresentModeKHR choosePresentMode(const std::vector<VkPresentModeKHR>& modes) {
    for (auto mode : modes) if (mode == VK_PRESENT_MODE_MAILBOX_KHR) return mode;
    return VK_PRESENT_MODE_FIFO_KHR;
}
VkExtent2D chooseExtent(const VkSurfaceCapabilitiesKHR& caps, GLFWwindow* window) {
    if (caps.currentExtent.width != UINT32_MAX) return caps.currentExtent;
    int width = 0, height = 0;
    glfwGetFramebufferSize(window, &width, &height);
    VkExtent2D result{static_cast<uint32_t>(width), static_cast<uint32_t>(height)};
    result.width = std::clamp(result.width, caps.minImageExtent.width, caps.maxImageExtent.width);
    result.height = std::clamp(result.height, caps.minImageExtent.height, caps.maxImageExtent.height);
    return result;
}
}

void VulkanRenderer::run(const Mesh& mesh) {
    activeMesh = &mesh;
    createWindow();
    context.initialize(window);
    createSwapchain();
    createImageViews();
    createDepthResources();
    createRenderPass();
    createDescriptorResources();
    createMeshBuffers(mesh);
    graphicsPipeline.create(context, renderPass, swapchainExtent,
                            "shaders/vertex.spv", "shaders/fragment.spv", descriptorLayout);
    createFramebuffers();
    createCommandPool();
    createCommandBuffers();
    createSyncObjects();

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        drawFrame();
    }
    vkDeviceWaitIdle(context.device);
    cleanup();
}

void VulkanRenderer::createWindow() {
    if (!glfwInit()) throw std::runtime_error("Не удалось инициализировать GLFW");
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    window = glfwCreateWindow(WIDTH, HEIGHT, "GeometryLab2 - Vulkan", nullptr, nullptr);
    if (!window) throw std::runtime_error("Не удалось создать окно GLFW");
}

void VulkanRenderer::createSwapchain() {
    VkSurfaceCapabilitiesKHR capabilities{};
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(context.physicalDevice, context.surface, &capabilities);
    uint32_t formatCount = 0, modeCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(context.physicalDevice, context.surface, &formatCount, nullptr);
    vkGetPhysicalDeviceSurfacePresentModesKHR(context.physicalDevice, context.surface, &modeCount, nullptr);
    std::vector<VkSurfaceFormatKHR> formats(formatCount);
    std::vector<VkPresentModeKHR> modes(modeCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(context.physicalDevice, context.surface, &formatCount, formats.data());
    vkGetPhysicalDeviceSurfacePresentModesKHR(context.physicalDevice, context.surface, &modeCount, modes.data());

    VkSurfaceFormatKHR surfaceFormat = chooseSurfaceFormat(formats);
    swapchainFormat = surfaceFormat.format;
    swapchainExtent = chooseExtent(capabilities, window);
    uint32_t imageCount = capabilities.minImageCount + 1;
    if (capabilities.maxImageCount && imageCount > capabilities.maxImageCount) imageCount = capabilities.maxImageCount;

    VkSwapchainCreateInfoKHR info{};
    info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    info.surface = context.surface;
    info.minImageCount = imageCount;
    info.imageFormat = surfaceFormat.format;
    info.imageColorSpace = surfaceFormat.colorSpace;
    info.imageExtent = swapchainExtent;
    info.imageArrayLayers = 1;
    info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    uint32_t families[] = {context.graphicsFamily, context.presentFamily};
    if (context.graphicsFamily != context.presentFamily) {
        info.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        info.queueFamilyIndexCount = 2;
        info.pQueueFamilyIndices = families;
    } else info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    info.preTransform = capabilities.currentTransform;
    info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    info.presentMode = choosePresentMode(modes);
    info.clipped = VK_TRUE;
    if (vkCreateSwapchainKHR(context.device, &info, nullptr, &swapchain) != VK_SUCCESS)
        throw std::runtime_error("Не удалось создать swapchain");
    vkGetSwapchainImagesKHR(context.device, swapchain, &imageCount, nullptr);
    swapchainImages.resize(imageCount);
    vkGetSwapchainImagesKHR(context.device, swapchain, &imageCount, swapchainImages.data());
}

VkImageView VulkanRenderer::createImageView(VkImage image, VkFormat format, VkImageAspectFlags aspect) {
    VkImageViewCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    info.image = image;
    info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    info.format = format;
    info.subresourceRange.aspectMask = aspect;
    info.subresourceRange.baseMipLevel = 0;
    info.subresourceRange.levelCount = 1;
    info.subresourceRange.baseArrayLayer = 0;
    info.subresourceRange.layerCount = 1;
    VkImageView view = VK_NULL_HANDLE;
    if (vkCreateImageView(context.device, &info, nullptr, &view) != VK_SUCCESS)
        throw std::runtime_error("Не удалось создать image view");
    return view;
}
void VulkanRenderer::createImageViews() {
    imageViews.reserve(swapchainImages.size());
    for (auto image : swapchainImages) imageViews.push_back(createImageView(image, swapchainFormat, VK_IMAGE_ASPECT_COLOR_BIT));
}

VkFormat VulkanRenderer::findDepthFormat() const {
    const VkFormat candidates[] = {VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT};
    for (VkFormat format : candidates) {
        VkFormatProperties props{};
        vkGetPhysicalDeviceFormatProperties(context.physicalDevice, format, &props);
        if (props.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) return format;
    }
    throw std::runtime_error("Не найден depth format");
}
void VulkanRenderer::createDepthResources() {
    VkFormat format = findDepthFormat();
    VkImageCreateInfo imageInfo{};
    imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.extent = {swapchainExtent.width, swapchainExtent.height, 1};
    imageInfo.mipLevels = 1; imageInfo.arrayLayers = 1;
    imageInfo.format = format; imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    imageInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT; imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (vkCreateImage(context.device, &imageInfo, nullptr, &depthImage) != VK_SUCCESS)
        throw std::runtime_error("Не удалось создать depth image");
    VkMemoryRequirements requirements{};
    vkGetImageMemoryRequirements(context.device, depthImage, &requirements);
    VkMemoryAllocateInfo allocation{};
    allocation.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocation.allocationSize = requirements.size;
    allocation.memoryTypeIndex = context.findMemoryType(requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (vkAllocateMemory(context.device, &allocation, nullptr, &depthMemory) != VK_SUCCESS)
        throw std::runtime_error("Не удалось выделить depth memory");
    vkBindImageMemory(context.device, depthImage, depthMemory, 0);
    depthView = createImageView(depthImage, format, VK_IMAGE_ASPECT_DEPTH_BIT);
}

void VulkanRenderer::createRenderPass() {
    VkAttachmentDescription color{};
    color.format = swapchainFormat; color.samples = VK_SAMPLE_COUNT_1_BIT;
    color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    color.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; color.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    color.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; color.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    VkAttachmentDescription depth{};
    depth.format = findDepthFormat(); depth.samples = VK_SAMPLE_COUNT_1_BIT;
    depth.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; depth.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; depth.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; depth.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    VkAttachmentDescription attachments[] = {color, depth};
    VkAttachmentReference colorRef{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkAttachmentReference depthRef{1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1; subpass.pColorAttachments = &colorRef;
    subpass.pDepthStencilAttachment = &depthRef;
    VkSubpassDependency dependency{};
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL; dependency.dstSubpass = 0;
    dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dependency.dstStageMask = dependency.srcStageMask;
    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    VkRenderPassCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    info.attachmentCount = 2; info.pAttachments = attachments;
    info.subpassCount = 1; info.pSubpasses = &subpass;
    info.dependencyCount = 1; info.pDependencies = &dependency;
    if (vkCreateRenderPass(context.device, &info, nullptr, &renderPass) != VK_SUCCESS)
        throw std::runtime_error("Не удалось создать render pass");
}

void VulkanRenderer::createDescriptorResources() {
    VkDescriptorSetLayoutBinding binding{};
    binding.binding = 0; binding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    binding.descriptorCount = 1; binding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    VkDescriptorSetLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = 1; layoutInfo.pBindings = &binding;
    if (vkCreateDescriptorSetLayout(context.device, &layoutInfo, nullptr, &descriptorLayout) != VK_SUCCESS)
        throw std::runtime_error("Не удалось создать descriptor set layout");

    uniformBuffer.create(context, sizeof(UniformData), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                         VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VkDescriptorPoolSize poolSize{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1};
    VkDescriptorPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.maxSets = 1; poolInfo.poolSizeCount = 1; poolInfo.pPoolSizes = &poolSize;
    if (vkCreateDescriptorPool(context.device, &poolInfo, nullptr, &descriptorPool) != VK_SUCCESS)
        throw std::runtime_error("Не удалось создать descriptor pool");
    VkDescriptorSetAllocateInfo alloc{};
    alloc.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    alloc.descriptorPool = descriptorPool; alloc.descriptorSetCount = 1; alloc.pSetLayouts = &descriptorLayout;
    if (vkAllocateDescriptorSets(context.device, &alloc, &descriptorSet) != VK_SUCCESS)
        throw std::runtime_error("Не удалось выделить descriptor set");
    VkDescriptorBufferInfo bufferInfo{uniformBuffer.buffer, 0, sizeof(UniformData)};
    VkWriteDescriptorSet write{};
    write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet = descriptorSet; write.dstBinding = 0;
    write.descriptorCount = 1; write.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    write.pBufferInfo = &bufferInfo;
    vkUpdateDescriptorSets(context.device, 1, &write, 0, nullptr);
}

void VulkanRenderer::createMeshBuffers(const Mesh& mesh) {
    std::vector<GpuVertex> vertices;
    vertices.reserve(mesh.getVertices().size());
    for (const Vertex& v : mesh.getVertices()) {
        vertices.push_back({{static_cast<float>(v.position.x), static_cast<float>(v.position.y), static_cast<float>(v.position.z)},
                            {static_cast<float>(v.normal.x), static_cast<float>(v.normal.y), static_cast<float>(v.normal.z)}});
    }
    std::vector<uint32_t> indices;
    indices.reserve(mesh.getTriangles().size() * 3);
    for (const Triangle& t : mesh.getTriangles()) {
        indices.push_back(static_cast<uint32_t>(t.a));
        indices.push_back(static_cast<uint32_t>(t.b));
        indices.push_back(static_cast<uint32_t>(t.c));
    }
    if (vertices.empty() || indices.empty()) throw std::runtime_error("Меш не содержит геометрии");
    vertexBuffer.create(context, vertices.size() * sizeof(GpuVertex), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    vertexBuffer.upload(context, vertices.data(), vertices.size() * sizeof(GpuVertex));
    indexBuffer.create(context, indices.size() * sizeof(uint32_t), VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                       VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    indexBuffer.upload(context, indices.data(), indices.size() * sizeof(uint32_t));
    indexCount = static_cast<uint32_t>(indices.size());
}

void VulkanRenderer::createFramebuffers() {
    for (auto view : imageViews) {
        VkImageView attachments[] = {view, depthView};
        VkFramebufferCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        info.renderPass = renderPass; info.attachmentCount = 2; info.pAttachments = attachments;
        info.width = swapchainExtent.width; info.height = swapchainExtent.height; info.layers = 1;
        VkFramebuffer framebuffer = VK_NULL_HANDLE;
        if (vkCreateFramebuffer(context.device, &info, nullptr, &framebuffer) != VK_SUCCESS)
            throw std::runtime_error("Не удалось создать framebuffer");
        framebuffers.push_back(framebuffer);
    }
}
void VulkanRenderer::createCommandPool() {
    VkCommandPoolCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    info.queueFamilyIndex = context.graphicsFamily;
    if (vkCreateCommandPool(context.device, &info, nullptr, &commandPool) != VK_SUCCESS)
        throw std::runtime_error("Не удалось создать command pool");
}
void VulkanRenderer::createCommandBuffers() {
    commandBuffers.resize(framebuffers.size());
    VkCommandBufferAllocateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    info.commandPool = commandPool; info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    info.commandBufferCount = static_cast<uint32_t>(commandBuffers.size());
    if (vkAllocateCommandBuffers(context.device, &info, commandBuffers.data()) != VK_SUCCESS)
        throw std::runtime_error("Не удалось выделить command buffers");
}
void VulkanRenderer::createSyncObjects() {
    VkSemaphoreCreateInfo semaphoreInfo{}; semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    VkFenceCreateInfo fenceInfo{}; fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO; fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
        if (vkCreateSemaphore(context.device, &semaphoreInfo, nullptr, &imageAvailable[i]) != VK_SUCCESS ||
            vkCreateSemaphore(context.device, &semaphoreInfo, nullptr, &renderFinished[i]) != VK_SUCCESS ||
            vkCreateFence(context.device, &fenceInfo, nullptr, &inFlight[i]) != VK_SUCCESS)
            throw std::runtime_error("Не удалось создать объекты синхронизации");
    }
}

void VulkanRenderer::updateUniformBuffer() {
    static auto start = std::chrono::steady_clock::now();
    float time = std::chrono::duration<float>(std::chrono::steady_clock::now() - start).count();
    Mat4 model = multiply(rotationY(time * 0.7), rotationX(-0.35));
    Camera camera(7.0, 1.0471975512, static_cast<double>(swapchainExtent.width) / swapchainExtent.height, 0.1, 100.0);
    Mat4 view = camera.getViewMatrix();
    Mat4 projection = camera.getProjectionMatrix();

    projection.values[1][1] *= -1.0;

    for (int column = 0; column < 4; ++column)
        projection.values[2][column] =
            0.5 * (projection.values[2][column] + projection.values[3][column]);
    Mat4 mvp = multiply(projection, multiply(view, model));

    UniformData data{};
    for (int row = 0; row < 4; ++row)
        for (int col = 0; col < 4; ++col) {
            data.mvp[col * 4 + row] = static_cast<float>(mvp.values[row][col]);
            data.model[col * 4 + row] = static_cast<float>(model.values[row][col]);
        }
    data.lightPosition[0] = 4.0f; data.lightPosition[1] = 5.0f; data.lightPosition[2] = 6.0f; data.lightPosition[3] = 1.0f;
    data.cameraPosition[0] = 0.0f; data.cameraPosition[1] = 0.0f; data.cameraPosition[2] = 7.0f; data.cameraPosition[3] = 1.0f;
    uniformBuffer.upload(context, &data, sizeof(data));
}

void VulkanRenderer::recordCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex) {
    VkCommandBufferBeginInfo begin{}; begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    vkBeginCommandBuffer(commandBuffer, &begin);
    VkClearValue clear[2]{};
    clear[0].color = {{0.035f, 0.045f, 0.065f, 1.0f}};
    clear[1].depthStencil = {1.0f, 0};
    VkRenderPassBeginInfo render{};
    render.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    render.renderPass = renderPass; render.framebuffer = framebuffers[imageIndex];
    render.renderArea.extent = swapchainExtent; render.clearValueCount = 2; render.pClearValues = clear;
    vkCmdBeginRenderPass(commandBuffer, &render, VK_SUBPASS_CONTENTS_INLINE);
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, graphicsPipeline.pipeline);
    VkDeviceSize offset = 0;
    vkCmdBindVertexBuffers(commandBuffer, 0, 1, &vertexBuffer.buffer, &offset);
    vkCmdBindIndexBuffer(commandBuffer, indexBuffer.buffer, 0, VK_INDEX_TYPE_UINT32);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, graphicsPipeline.layout,
                            0, 1, &descriptorSet, 0, nullptr);
    vkCmdDrawIndexed(commandBuffer, indexCount, 1, 0, 0, 0);
    vkCmdEndRenderPass(commandBuffer);
    if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS) throw std::runtime_error("Не удалось записать command buffer");
}

void VulkanRenderer::drawFrame() {
    vkWaitForFences(context.device, 1, &inFlight[currentFrame], VK_TRUE, UINT64_MAX);
    uint32_t imageIndex = 0;
    VkResult result = vkAcquireNextImageKHR(context.device, swapchain, UINT64_MAX,
                                            imageAvailable[currentFrame], VK_NULL_HANDLE, &imageIndex);
    if (result == VK_ERROR_OUT_OF_DATE_KHR) { recreateSwapchain(); return; }
    if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) throw std::runtime_error("Не удалось получить swapchain image");
    vkResetFences(context.device, 1, &inFlight[currentFrame]);
    updateUniformBuffer();
    vkResetCommandBuffer(commandBuffers[imageIndex], 0);
    recordCommandBuffer(commandBuffers[imageIndex], imageIndex);

    VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo submit{};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit.waitSemaphoreCount = 1; submit.pWaitSemaphores = &imageAvailable[currentFrame];
    submit.pWaitDstStageMask = &waitStage;
    submit.commandBufferCount = 1; submit.pCommandBuffers = &commandBuffers[imageIndex];
    submit.signalSemaphoreCount = 1; submit.pSignalSemaphores = &renderFinished[currentFrame];
    if (vkQueueSubmit(context.graphicsQueue, 1, &submit, inFlight[currentFrame]) != VK_SUCCESS)
        throw std::runtime_error("Не удалось отправить команды GPU");
    VkPresentInfoKHR present{};
    present.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    present.waitSemaphoreCount = 1; present.pWaitSemaphores = &renderFinished[currentFrame];
    present.swapchainCount = 1; present.pSwapchains = &swapchain; present.pImageIndices = &imageIndex;
    result = vkQueuePresentKHR(context.presentQueue, &present);
    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR) recreateSwapchain();
    else if (result != VK_SUCCESS) throw std::runtime_error("Не удалось вывести кадр");
    currentFrame = (currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}

void VulkanRenderer::cleanupSwapchain() {
    for (auto framebuffer : framebuffers) vkDestroyFramebuffer(context.device, framebuffer, nullptr);
    framebuffers.clear();
    if (depthView) vkDestroyImageView(context.device, depthView, nullptr);
    if (depthImage) vkDestroyImage(context.device, depthImage, nullptr);
    if (depthMemory) vkFreeMemory(context.device, depthMemory, nullptr);
    depthView = VK_NULL_HANDLE; depthImage = VK_NULL_HANDLE; depthMemory = VK_NULL_HANDLE;
    for (auto view : imageViews) vkDestroyImageView(context.device, view, nullptr);
    imageViews.clear();
    if (swapchain) vkDestroySwapchainKHR(context.device, swapchain, nullptr);
    swapchain = VK_NULL_HANDLE;
}
void VulkanRenderer::recreateSwapchain() {
    int width = 0, height = 0;
    glfwGetFramebufferSize(window, &width, &height);
    while (width == 0 || height == 0) {
        glfwWaitEvents();
        glfwGetFramebufferSize(window, &width, &height);
    }
    vkDeviceWaitIdle(context.device);
    cleanupSwapchain();
    createSwapchain(); createImageViews(); createDepthResources(); createFramebuffers();
    graphicsPipeline.destroy(context.device);
    graphicsPipeline.create(context, renderPass, swapchainExtent,
                            "shaders/vertex.spv", "shaders/fragment.spv", descriptorLayout);
    commandBuffers.clear();
    createCommandBuffers();
}
void VulkanRenderer::cleanup() {
    if (!context.device) return;
    vkDeviceWaitIdle(context.device);
    cleanupSwapchain();
    graphicsPipeline.destroy(context.device);
    if (renderPass) vkDestroyRenderPass(context.device, renderPass, nullptr);
    if (descriptorPool) vkDestroyDescriptorPool(context.device, descriptorPool, nullptr);
    if (descriptorLayout) vkDestroyDescriptorSetLayout(context.device, descriptorLayout, nullptr);
    uniformBuffer.destroy(); vertexBuffer.destroy(); indexBuffer.destroy();
    for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
        if (imageAvailable[i]) vkDestroySemaphore(context.device, imageAvailable[i], nullptr);
        if (renderFinished[i]) vkDestroySemaphore(context.device, renderFinished[i], nullptr);
        if (inFlight[i]) vkDestroyFence(context.device, inFlight[i], nullptr);
    }
    if (commandPool) vkDestroyCommandPool(context.device, commandPool, nullptr);
    context.cleanup();
    if (window) glfwDestroyWindow(window);
    glfwTerminate();
}
