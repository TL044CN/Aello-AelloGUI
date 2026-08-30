/**
 * @file ImGuiLayer.cpp
 * @author Shodan
 * @brief Owns the Dear ImGui context and its GLFW+Vulkan backends
 * @version 0.1
 * @date 2026-08-23
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_GUI/Core/ImGuiLayer.hpp"

#include <Aello/Core/Exceptions.hpp>
#include <Aello/Core/IWindow.hpp>
#include <Aello/Core/Logger.hpp>
#include <Aello/Event/CharEvent.hpp>
#include <Aello/Event/CursorEvent.hpp>
#include <Aello/Event/KeyboardEvent.hpp>
#include <Aello/Event/MouseButtonEvent.hpp>
#include <Aello/Event/MouseScrollEvent.hpp>
#include <Aello/Platform/Vulkan/VulkanRenderer.hpp>

#include <imgui.h>

#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_vulkan.h>

#include <GLFW/glfw3.h>

namespace {

/// @brief Minimum descriptor-set count the ImGui Vulkan backend accepts for
///        its own DescriptorPoolSize-based auto-created pool (see
///        IMGUI_IMPL_VULKAN_MINIMUM_SAMPLED_IMAGE_POOL_SIZE) - comfortably
///        above the minimum of 8 to leave room for future custom textures
///        (e.g. asset-preview thumbnails) beyond ImGui's own font atlas.
constexpr uint32_t ceImGuiDescriptorPoolSize = 64;

void checkVulkanResult(VkResult result) {
    if (result != VK_SUCCESS) {
        throw Aello::Exceptions::RendererException("ImGui Vulkan backend call failed");
    }
}

} // namespace

namespace Aello::GUI {

ImGuiLayer::ImGuiLayer(IWindow& window, std::vector<std::filesystem::path> extraFontPaths)
    : mWindow(&window), mExtraFontPaths(std::move(extraFontPaths)) {}

ImGuiLayer::~ImGuiLayer() = default;

void ImGuiLayer::onAttach(IRenderer& renderer) {
    auto& vulkanRenderer = dynamic_cast<VulkanRenderer&>(renderer);
    auto* glfwWindow = static_cast<GLFWwindow*>(mWindow->getNativeWindow());

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();

    if (not mExtraFontPaths.empty()) {
        // Keep the default font as index 0/the app-wide default - an extra
        // font is only ever selected explicitly via ImGui::PushFont(), never
        // implicitly by being the first one added (see this class's own
        // ImFontAtlas ordering note in its header).
        io.Fonts->AddFontDefault();
        for (const std::filesystem::path& path : mExtraFontPaths) {
            ImFont* font = io.Fonts->AddFontFromFileTTF(path.string().c_str(), 16.0f);
            if (not font) AELLO_LOG_WARNING("ImGuiLayer", "Failed to load font '{}'", path.string());
            mExtraFonts.push_back(font); // still push nullptr - keeps index alignment with mExtraFontPaths
        }
    }

    // install_callbacks=false: this layer feeds ImGui's IO itself (see this
    // class's own doc comment) instead of letting the backend install raw
    // GLFW callbacks that can't consult WantCaptureMouse/WantCaptureKeyboard.
    ImGui_ImplGlfw_InitForVulkan(glfwWindow, false);

    ImGui_ImplVulkan_InitInfo initInfo{};
    initInfo.ApiVersion = VK_API_VERSION_1_3;
    initInfo.Instance = vulkanRenderer.getInstance();
    initInfo.PhysicalDevice = vulkanRenderer.getPhysicalDevice();
    initInfo.Device = vulkanRenderer.getLogicalDevice();
    initInfo.QueueFamily =
        vulkanRenderer.getGraphicsQueueFamily(); // used for the backend's own texture-upload command pool
    initInfo.Queue = vulkanRenderer.getGraphicsQueue();
    initInfo.DescriptorPoolSize = ceImGuiDescriptorPoolSize; // backend creates+owns its own pool
    initInfo.MinImageCount = 2;
    initInfo.ImageCount = vulkanRenderer.getSwapchainImageCount();
    initInfo.PipelineCache = vulkanRenderer.getPipelineCache();
    initInfo.PipelineInfoMain.RenderPass = vulkanRenderer.getRenderPass();
    initInfo.PipelineInfoMain.Subpass = 0;
    initInfo.PipelineInfoMain.MSAASamples = vulkanRenderer.getMsaaSampleCount();
    initInfo.CheckVkResultFn = checkVulkanResult;

    ImGui_ImplVulkan_Init(&initInfo);

    mInitialized = true;
}

void ImGuiLayer::onDetach() {}

void ImGuiLayer::onDestroy(IRenderer& renderer) {
    if (not mInitialized) return;
    dynamic_cast<VulkanRenderer&>(renderer).waitIdle();

    ImGui_ImplVulkan_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    mInitialized = false;
}

void ImGuiLayer::onUpdate(float /*deltaTime*/, IRenderer& /*renderer*/) {
    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void ImGuiLayer::onRender(IRenderer& renderer) {
    ImGui::Render();
    ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(),
                                    dynamic_cast<VulkanRenderer&>(renderer).getCurrentCommandBuffer());
}

bool ImGuiLayer::onCursorMove(const CursorEvent& event) {
    ImGui_ImplGlfw_CursorPosCallback(static_cast<GLFWwindow*>(mWindow->getNativeWindow()), event.getXPos(),
                                     event.getYPos());
    return ImGui::GetIO().WantCaptureMouse;
}

bool ImGuiLayer::onMouseButton(const MouseButtonEvent& event) {
    ImGui_ImplGlfw_MouseButtonCallback(static_cast<GLFWwindow*>(mWindow->getNativeWindow()), event.getButton(),
                                       event.getAction(), event.getMods());
    return ImGui::GetIO().WantCaptureMouse;
}

bool ImGuiLayer::onMouseScroll(const MouseScrollEvent& event) {
    ImGui_ImplGlfw_ScrollCallback(static_cast<GLFWwindow*>(mWindow->getNativeWindow()), event.getOffsetX(),
                                  event.getOffsetY());
    return ImGui::GetIO().WantCaptureMouse;
}

bool ImGuiLayer::onKeyboard(const KeyboardEvent& event) {
    ImGui_ImplGlfw_KeyCallback(static_cast<GLFWwindow*>(mWindow->getNativeWindow()), event.getKey(),
                               event.getScancode(), event.getAction(), event.getMods());
    return ImGui::GetIO().WantCaptureKeyboard;
}

bool ImGuiLayer::onChar(const CharEvent& event) {
    ImGui_ImplGlfw_CharCallback(static_cast<GLFWwindow*>(mWindow->getNativeWindow()), event.getCodepoint());
    return ImGui::GetIO().WantCaptureKeyboard;
}

} // namespace Aello::GUI
