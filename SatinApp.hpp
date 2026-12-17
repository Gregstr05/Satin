//
// Created by gregstr on 16.12.26.
//

#pragma once

#include <Application.hpp>

class SatinApp : public silk::Application {
public:
    SatinApp() = default;

    void OnInit(const silk::VulkanContext &ctx, const silk::Swapchain &swapchain, silk::Window &window) override;
    void OnUpdate(float dt) override;

    void OnRender(const silk::FrameInfo &info) override;
    void OnResize(const silk::Swapchain &swapchain) override;

    void OnShutdown(const silk::VulkanContext &ctx) override;

private:
    void CreateFramebuffers(const silk::Swapchain &swapchain);
    void DestroyFramebuffers();


    silk::Window *m_window;
    const silk::VulkanContext *m_ctx;

    VkRenderPass m_renderPass;
    std::vector<VkFramebuffer> m_framebuffers;

    VkPipelineLayout m_pipelineLayout;
    VkPipeline m_pipeline;

    silk::math::Vector3 translation = silk::math::Vector3(0.f, 0.f, 0.f);
    silk::math::Vector3 m_triangleColor = silk::math::Vector3(1.f, 0.f, 1.f);
    VkDeviceMemory m_vertexBufferMemory;
    VkBuffer m_vertexBuffer;
};
