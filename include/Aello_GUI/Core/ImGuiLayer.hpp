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

/// @brief Brackets every other ImGui-drawing layer's frame: starts a new
///        ImGui frame early, submits its draw data to the GPU last
/// @details Push this layer LAST (see Application::mLayers - layers pushed
///          later render on top and get first crack at input events). Any
///          other layer that wants to draw ImGui content (a debug panel, an
///          inspector, ...) must build it from its own onRender(), not
///          onUpdate() - ImGui::NewFrame() only runs once every layer's
///          onUpdate() has had a chance to run (this layer's own onUpdate(),
///          wherever it falls in push order, still runs before Application's
///          separate onRender loop begins), and ImGui::Render() only runs
///          after every other layer's onRender() has (guaranteed by this
///          layer being last), so building UI in onRender() is always
///          between the two. No other coordination between windows is
///          needed - each just calls ImGui::Begin()/End() (or a persistent
///          Aello_GUI window wrapper doing the same) from its own onRender().
/// @details Feeds Aello's own input events into ImGui manually (rather than
///          letting imgui_impl_glfw install its own GLFW callbacks) so
///          ImGuiIO::WantCaptureMouse/WantCaptureKeyboard can decide whether
///          the event is consumed here or forwarded to the layers underneath
///          - installing GLFW callbacks instead would deliver every event to
///          both ImGui and gameplay unconditionally, with no way to suppress
///          the latter while a debug panel has focus.
/// @ingroup cpp_api
class ImGuiLayer : public ILayer {
private:
    IWindow* mWindow = nullptr;
    bool mInitialized = false;
    std::vector<std::filesystem::path> mExtraFontPaths;
    std::vector<ImFont*> mExtraFonts; ///< Same order as mExtraFontPaths, populated in onAttach()

public:
    /// @param window The application's window - must outlive this layer, and
    ///                must be a GLFWWindow (this layer talks to GLFW/Vulkan
    ///                directly, same restriction VulkanRenderer itself has)
    /// @param extraFontPaths Extra TTF/OTF fonts to load alongside ImGui's own
    ///                       default font (which stays loaded and remains the
    ///                       app's default - these are additional, retrieved
    ///                       via getExtraFonts() for a caller to ImGui::PushFont()
    ///                       selectively, e.g. AelloEdit's viewport gizmo labels).
    ///                       Paths are resolved the same way every other
    ///                       relative asset path in this app is (relative to
    ///                       the process's own CWD/build output dir). Empty by
    ///                       default - no behavior change for a caller that
    ///                       doesn't pass any.
    explicit ImGuiLayer(IWindow& window, std::vector<std::filesystem::path> extraFontPaths = {});

    ~ImGuiLayer() override;

    /// @brief Creates the ImGui context and initializes its GLFW+Vulkan
    ///        backends against this renderer's instance/device/render pass
    void onAttach(IRenderer& renderer) override;

    void onDetach() override;

    /// @brief Shuts down the ImGui backends and destroys the context
    void onDestroy(IRenderer& renderer) override;

    /// @brief Finalizes and submits this frame's ImGui draw data - must run
    ///        after every other ImGui-drawing layer's onRender(), see this
    ///        class's own doc comment
    void onRender(IRenderer& renderer) override;

    /// @brief Starts a new ImGui frame (ImGui_ImplVulkan_NewFrame() /
    ///        ImGui_ImplGlfw_NewFrame() / ImGui::NewFrame())
    void onUpdate(float deltaTime, IRenderer& renderer) override;

    /// @brief Feeds the event into ImGui; consumes it if ImGui wants mouse
    ///        input (e.g. a debug panel is hovered/being dragged)
    bool onCursorMove(const CursorEvent& event) override;

    /// @copydoc onCursorMove
    bool onMouseButton(const MouseButtonEvent& event) override;

    /// @copydoc onCursorMove
    bool onMouseScroll(const MouseScrollEvent& event) override;

    /// @brief Feeds the event into ImGui; consumes it if ImGui wants keyboard
    ///        input (e.g. a text field has focus)
    bool onKeyboard(const KeyboardEvent& event) override;

    /// @copydoc onKeyboard
    bool onChar(const CharEvent& event) override;

    /// @brief Get the fonts loaded from the constructor's extraFontPaths, in
    ///        the same order - empty (not yet loaded) until onAttach() has run.
    ///        A returned font is never the default - a caller must
    ///        ImGui::PushFont(font)/PopFont() around whatever it draws with it
    const std::vector<ImFont*>& getExtraFonts() const {
        return mExtraFonts;
    }
};

} // namespace Aello::GUI
