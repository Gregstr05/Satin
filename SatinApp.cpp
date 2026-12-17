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

#include <volk.h>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_vulkan.h"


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
    }, {
        {0, sizeof(silk::math::Vector3)}
    }, {
        {0, 0, VK_FORMAT_R32G32B32_SFLOAT}
    });

    vkDestroyShaderModule(m_ctx->Device(), vert, nullptr);
    vkDestroyShaderModule(m_ctx->Device(), frag, nullptr);

    // IMGUI temporary
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

    ImGui_ImplGlfw_InitForVulkan(static_cast<GLFWwindow *>(m_window->GetRawWindowHandle()), true);

    ImGui_ImplVulkan_InitInfo info{};
    info.ApiVersion = VK_API_VERSION_1_3;
    info.Instance = ctx.Instance();
    info.PhysicalDevice = ctx.PhysicalDevice();
    info.Device = ctx.Device();
    info.QueueFamily = ctx.GraphicsFamily();
    info.Queue = ctx.GraphicsQueue();
    info.DescriptorPoolSize =
            IMGUI_IMPL_VULKAN_MINIMUM_SAMPLED_IMAGE_POOL_SIZE;
    info.MinImageCount = 2;
    info.ImageCount = swapchain.ImageCount();
    info.PipelineInfoMain.RenderPass = m_renderPass;
    info.PipelineInfoMain.Subpass = 0;
    info.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;

    ImGui_ImplVulkan_Init(&info);

    VkBufferCreateInfo bufferInfo = {};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = 12*6;
    bufferInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    vkCreateBuffer(m_ctx->Device(), &bufferInfo, nullptr, &m_vertexBuffer);

    m_vertexBufferMemory = silk::vk::AllocateMemory(*m_ctx, m_vertexBuffer, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

    vkBindBufferMemory(m_ctx->Device(), m_vertexBuffer, m_vertexBufferMemory, 0);

    std::vector<silk::math::Vector3> vertices = {
        {-0.5f, 0.5f, 0.f},
        {-0.5f, -0.5f, 0.f},
        {0.5f, -0.5f, 0.f},
        {-0.5f,  0.5f, 0.f},
        {0.5f, -0.5f, 0.f},
        {0.5f, 0.5f, 0.f}
    };

    void* data;
    vkMapMemory(m_ctx->Device(), m_vertexBufferMemory, 0, 12*6, 0, &data);
    memcpy(data, vertices.data(), 12*6);
    vkUnmapMemory(m_ctx->Device(), m_vertexBufferMemory);
}

void SatinApp::OnRender(const silk::FrameInfo &info)
{
    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    ImGui::Begin("Silk Satin");
    ImGui::DragFloat3("translation", &translation.x, 0.1f);
    ImGui::ColorEdit3("color", &m_triangleColor[0]);
    ImGui::End();

    ImGui::Render();

    float aspecRatio = static_cast<float>(info.extent.width) / static_cast<float>(info.extent.height);
    // Model View Projection matrix (multiplied in reverse order due to matrix representation
    silk::math::Matrix4 mvp = silk::math::Perspective(1.f, aspecRatio, 0.1f, 100.f) *
            silk::math::LookAt(silk::math::Vector3(0.f, 1.f, 2.f), silk::math::Vector3(0.f, 0.f, 0.f))*
            silk::math::TRS(translation,
                            silk::math::Quat::FromAxisAngle(silk::math::Vector3(0.f, 0.f, 1.f), 0),
                            silk::math::Vector3(1.f, 1.f, 1.f));

    silk::vk::BindVertexBuffer(info.cmd, m_vertexBuffer);

    silk::vk::BeginRenderPass(info.cmd, m_renderPass, m_framebuffers[info.swapchainIndex], info.extent);
    silk::vk::BindGraphicsPipeline(info.cmd, m_pipeline);
    silk::vk::SetViewportScissor(info.cmd, info.extent);
    silk::vk::PushConstants<silk::math::Matrix4>(info.cmd, m_pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, mvp.Transpose());
    silk::vk::PushConstants<silk::math::Vector3>(info.cmd, m_pipelineLayout, VK_SHADER_STAGE_FRAGMENT_BIT, m_triangleColor, 64);
    silk::vk::Draw(info.cmd, 6);

    ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), info.cmd);
    silk::vk::EndRenderPass(info.cmd);
}

void SatinApp::OnResize(const silk::Swapchain &swapchain)
{
    DestroyFramebuffers();
    CreateFramebuffers(swapchain);
}

void SatinApp::OnShutdown(const silk::VulkanContext &ctx)
{
    vkDestroyBuffer(m_ctx->Device(), m_vertexBuffer, nullptr);
    vkFreeMemory(m_ctx->Device(), m_vertexBufferMemory, nullptr);

    DestroyFramebuffers();
    ImGui_ImplVulkan_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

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
