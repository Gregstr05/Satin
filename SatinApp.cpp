//
// Created by gregstr on 16.12.26.
//

#include "SatinApp.hpp"

#include <Commands.hpp>
#include <Create.hpp>
#include <iostream>
#include <MathUtils.hpp>
#include <Matrix.hpp>
#include <ostream>


void SatinApp::OnInit(const silk::VulkanContext &ctx, const silk::Swapchain &swapchain, silk::Window &window)
{
    m_ctx = &ctx;

    m_window = &window;

    m_renderPass = silk::vk::CreateRenderPass(m_ctx->Device(), swapchain.Format());

    CreateFramebuffers(swapchain);

    VkShaderModule vert, frag;
    vert = silk::vk::CreateShaderModule(m_ctx->Device(), "shaders/vert.spv");
    frag = silk::vk::CreateShaderModule(m_ctx->Device(), "shaders/frag.spv");

    m_pipelineLayout = silk::vk::CreatePipelineLayout(m_ctx->Device(),{
        {VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(silk::math::Matrix4)},
        {VK_SHADER_STAGE_FRAGMENT_BIT, sizeof(silk::math::Matrix4), sizeof(silk::math::Vector3)},
    });

    m_pipeline = silk::vk::CreateGraphicsPipeline(m_ctx->Device(), m_renderPass, m_pipelineLayout, {
        {VK_SHADER_STAGE_VERTEX_BIT, vert},
        {VK_SHADER_STAGE_FRAGMENT_BIT, frag},
    });

    vkDestroyShaderModule(m_ctx->Device(), vert, nullptr);
    vkDestroyShaderModule(m_ctx->Device(), frag, nullptr);
}

void SatinApp::OnRender(const silk::FrameInfo &info)
{
    float aspecRatio = static_cast<float>(info.extent.width) / static_cast<float>(info.extent.height);
    // Model View Projection matrix (multiplied in reverse order due to matrix representation
    silk::math::Matrix4 mvp = silk::math::Perspective(1.f, aspecRatio, 0.1f, 100.f) *
            silk::math::LookAt(silk::math::Vector3(0.f, 1.f, 2.f), silk::math::Vector3(0.f, 0.f, 0.f))*
            silk::math::TRS(translation,
                            silk::math::Quat::FromAxisAngle(silk::math::Vector3(0.f, 0.f, 1.f), 0),
                            silk::math::Vector3(1.f, 1.f, 1.f));

    silk::vk::BeginRenderPass(info.cmd, m_renderPass, m_framebuffers[info.swapchainIndex], info.extent);
    silk::vk::BindGraphicsPipeline(info.cmd, m_pipeline);
    silk::vk::SetViewportScissor(info.cmd, info.extent);
    silk::vk::PushConstants<silk::math::Matrix4>(info.cmd, m_pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, mvp.Transpose());
    silk::vk::PushConstants<silk::math::Vector3>(info.cmd, m_pipelineLayout, VK_SHADER_STAGE_FRAGMENT_BIT, silk::math::Vector3(1.f, 0.f, 1.f), 64);
    silk::vk::Draw(info.cmd, 3);
    silk::vk::EndRenderPass(info.cmd);
}

void SatinApp::OnResize(const silk::Swapchain &swapchain)
{
    DestroyFramebuffers();
    CreateFramebuffers(swapchain);
}

void SatinApp::OnShutdown(const silk::VulkanContext &ctx)
{
    DestroyFramebuffers();
    vkDestroyPipeline(m_ctx->Device(), m_pipeline, nullptr);
    vkDestroyPipelineLayout(m_ctx->Device(), m_pipelineLayout, nullptr);
    vkDestroyRenderPass(m_ctx->Device(), m_renderPass, nullptr);
}

void SatinApp::CreateFramebuffers(const silk::Swapchain &swapchain)
{
    m_framebuffers.reserve(swapchain.ImageCount());
    for (uint32_t i = 0; i < swapchain.ImageCount(); ++i)
    {
        m_framebuffers.push_back(silk::vk::CreateFramebuffer(m_ctx->Device(), m_renderPass, swapchain.View(i), swapchain.Extent()));
    }
}

void SatinApp::DestroyFramebuffers()
{
    for (VkFramebuffer framebuffer : m_framebuffers)
        vkDestroyFramebuffer(m_ctx->Device(), framebuffer, nullptr);
    m_framebuffers.clear();
}

void SatinApp::OnUpdate(float dt)
{
    if (m_window->IsKeyDown(silk::Key::Escape))
    {
        std::cout << "ESC -> Goodbye :)" << std::endl;
        m_window->RequestClose();
    }

    if (m_window->IsKeyDown(silk::Key::W))
        translation.y += 1*dt;
    if (m_window->IsKeyDown(silk::Key::S))
        translation.y -= 1*dt;
    if (m_window->IsKeyDown(silk::Key::A))
        translation.x -= 1*dt;
    if (m_window->IsKeyDown(silk::Key::D))
        translation.x += 1*dt;

    if (m_window->IsKeyDown(silk::Key::Q))
        translation.z += 1*dt;
    if (m_window->IsKeyDown(silk::Key::E))
        translation.z -= 1*dt;
}
