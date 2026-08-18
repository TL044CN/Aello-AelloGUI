/**
 * @file DebugMenuLayer.hpp
 * @author Shodan
 * @brief F2-toggled launcher for the debug inspector windows
 * @version 0.1
 * @date 2026-08-17
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include "Aello_GUI/Core/GUILayer.hpp"

#include <Aello/Event/InputEvent_fwd.hpp>
#include <Aello/Renderer/ILayer.hpp>
#include <Aello/Resource/Resource_fwd.hpp>

#include <cstdint>
#include <memory>

namespace Aello::GUI {

/// @brief F2 opens/closes a small launcher panel with one button per debug
///        window; unlike a pause menu, does not freeze or swallow input for
///        the app underneath - only F2 itself is intercepted, everything
///        else forwards to the inner GUILayer, which only consumes input a
///        debug widget currently has focus for (see GUILayer::onKeyboard()'s
///        own doc comment)
/// @details Owns its own internal GUI::GUILayer by composition, same shape as
///          AelloArcade's PauseMenuLayer - every ILayer method below just
///          forwards to it, existing purely so this one class can also
///          intercept the raw F2 key.
class DebugMenuLayer : public ILayer {
private:
    std::unique_ptr<GUILayer> mGuiLayer;
    IWidget* mPanel = nullptr;

public:
    /// @param width The main window's width, in pixels
    /// @param height The main window's height, in pixels
    /// @param font Font for this menu's own widget labels - must outlive this layer
    /// @param logWindow Toggled by the "Log" button - must outlive this layer
    /// @param spriteWindow Toggled by the "Sprites" button - must outlive this layer
    /// @param materialWindow Toggled by the "Materials" button - must outlive this layer
    DebugMenuLayer(uint32_t width, uint32_t height, std::shared_ptr<IFontAsset> font, IWidget* logWindow,
                   IWidget* spriteWindow, IWidget* materialWindow);

    void onAttach(IRenderer& renderer) override;

    void onDetach() override;

    void onDestroy(IRenderer& renderer) override;

    void onRender(IRenderer& renderer) override;

    void onUpdate(float deltaTime, IRenderer& renderer) override;

    bool onCursorMove(const CursorEvent& event) override;

    bool onMouseButton(const MouseButtonEvent& event) override;

    bool onMouseScroll(const MouseScrollEvent& event) override;

    bool onChar(const CharEvent& event) override;

    bool onWindowResize(const WindowResizeEvent& event) override;

    /// @brief F2 toggles the launcher panel and always consumes; every other
    ///        key forwards to the inner GUILayer (see this class's own doc
    ///        comment on why that's not a blanket swallow like PauseMenuLayer's)
    bool onKeyboard(const KeyboardEvent& event) override;
};

} // namespace Aello::GUI
