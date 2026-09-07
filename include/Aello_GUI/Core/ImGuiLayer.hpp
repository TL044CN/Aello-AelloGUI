/**
 * @file ImGuiLayer.hpp
 * @author Shodan
 * @brief Owns the Dear ImGui context and its GLFW+Vulkan backends
 * @version 0.1
 * @date 2026-08-23
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <Aello/Event/InputEvent_fwd.hpp>
#include <Aello/Renderer/ILayer.hpp>

#include <filesystem>
#include <vector>

struct ImFont;

namespace Aello {

class IWindow;

}

namespace Aello::GUI {

/// @brief Manages the Dear ImGui context and handles input for ImGui-drawing layers.
/// @details Push this layer last. Draw ImGui content from onRender(), not onUpdate(). Consumes input when ImGui has
/// focus.
/// @ingroup cpp_api
class ImGuiLayer : public ILayer {
private:
    IWindow* mWindow = nullptr;
    bool mInitialized = false;
    std::vector<std::filesystem::path> mExtraFontPaths;
    std::vector<ImFont*> mExtraFonts;

public:
    /// @brief Construct an ImGui layer.
    /// @param window The application's window; must be a GLFWWindow
    /// @param extraFontPaths Extra TTF/OTF fonts to load; paths are resolved relative to the process CWD
    explicit ImGuiLayer(IWindow& window, std::vector<std::filesystem::path> extraFontPaths = {});

    ~ImGuiLayer() override;

    void onAttach(IRenderer& renderer) override;

    void onDetach() override;

    void onDestroy(IRenderer& renderer) override;

    void onRender(IRenderer& renderer) override;

    void onUpdate(float deltaTime, IRenderer& renderer) override;

    bool onCursorMove(const CursorEvent& event) override;

    bool onMouseButton(const MouseButtonEvent& event) override;

    bool onMouseScroll(const MouseScrollEvent& event) override;

    bool onKeyboard(const KeyboardEvent& event) override;

    bool onChar(const CharEvent& event) override;

    /// @brief Get fonts loaded from extraFontPaths, in the same order.
    /// @details Returns empty until onAttach() runs. Call ImGui::PushFont()/PopFont() to use them.
    const std::vector<ImFont*>& getExtraFonts() const {
        return mExtraFonts;
    }
};

} // namespace Aello::GUI
