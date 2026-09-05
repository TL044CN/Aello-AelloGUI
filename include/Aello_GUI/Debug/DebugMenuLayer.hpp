/**
 * @file DebugMenuLayer.hpp
 * @author Shodan
 * @brief F2-toggled launcher for the debug inspector windows
 * @version 0.1
 * @date 2026-08-23
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include "Aello_GUI/Debug/LogWindow.hpp"
#include "Aello_GUI/Debug/MaterialDebugWindow.hpp"
#include "Aello_GUI/Debug/PreviewWindow.hpp"
#include "Aello_GUI/Debug/SpriteDebugWindow.hpp"

#include <Aello/Event/InputEvent_fwd.hpp>
#include <Aello/Renderer/ILayer.hpp>

namespace Aello::GUI {

class AssetPreviewLayer;

/// @brief F2 opens/closes a small ImGui launcher window with one button per
///        debug window (Log/Sprites/Materials); unlike a pause menu, does not
///        freeze or swallow input for the app underneath - input is only ever
///        consumed by ImGuiLayer itself, based on ImGuiIO::WantCaptureMouse/
///        WantCaptureKeyboard, not by this layer
/// @details Must be pushed BEFORE ImGuiLayer (which must be pushed last) - see
///          ImGuiLayer's own doc comment on frame ordering. Owns the three
///          debug windows directly (LogWindow/SpriteDebugWindow/
///          MaterialDebugWindow), each a plain draw()-per-frame helper, not
///          an ILayer of its own - there's exactly one ImGui frame per
///          application frame regardless of how many debug windows are open,
///          so only ImGuiLayer itself needs layer-level frame bracketing.
/// @ingroup cpp_api
class DebugMenuLayer : public ILayer {
private:
    LogWindow mLogWindow;
    SpriteDebugWindow mSpriteWindow;
    PreviewWindow mPreviewWindow; ///< Declared before mMaterialWindow - see the constructor's init list
    MaterialDebugWindow mMaterialWindow;
    bool mMenuOpen = false;

public:
    /// @param resourceManager Forwarded to MaterialDebugWindow - must outlive
    ///                        this layer
    /// @param renderer Forwarded to MaterialDebugWindow - must outlive this
    ///                 layer
    /// @param previewLayer Forwarded to MaterialDebugWindow/PreviewWindow -
    ///                     must outlive this layer
    DebugMenuLayer(ResourceManager& resourceManager, IRenderer& renderer, AssetPreviewLayer& previewLayer);

    void onAttach(IRenderer& renderer) override;

    void onDetach() override;

    void onRender(IRenderer& renderer) override;

    void onUpdate(float deltaTime, IRenderer& renderer) override;

    /// @brief F2 toggles the launcher window (on press only) and is consumed;
    ///        every other key is left unconsumed - ImGuiLayer (pushed after
    ///        this layer, so it sees every key FIRST - see Application::
    ///        onEvent()'s own doc comment on reverse dispatch order) has
    ///        already had its chance to capture the key by the time this
    ///        override even runs, so there is nothing left here to forward to
    bool onKeyboard(const KeyboardEvent& event) override;
};

} // namespace Aello::GUI
