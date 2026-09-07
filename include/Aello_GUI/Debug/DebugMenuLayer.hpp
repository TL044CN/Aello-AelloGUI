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

/// @brief F2 opens/closes a debug launcher window with buttons for debug windows
/// @details Push this layer before ImGuiLayer. It owns the debug windows as
///          helpers, not as ILayers of their own.
/// @ingroup cpp_api
class DebugMenuLayer : public ILayer {
private:
    LogWindow mLogWindow;
    SpriteDebugWindow mSpriteWindow;
    PreviewWindow mPreviewWindow; ///< Declared before mMaterialWindow - see the constructor's init list
    MaterialDebugWindow mMaterialWindow;
    bool mMenuOpen = false;

public:
    /// @brief Construct a DebugMenuLayer
    /// @param resourceManager Must outlive this layer
    /// @param renderer Must outlive this layer
    /// @param previewLayer Must outlive this layer
    DebugMenuLayer(ResourceManager& resourceManager, IRenderer& renderer, AssetPreviewLayer& previewLayer);

    void onAttach(IRenderer& renderer) override;

    void onDetach() override;

    void onRender(IRenderer& renderer) override;

    void onUpdate(float deltaTime, IRenderer& renderer) override;

    /// @brief F2 toggles the launcher window and is consumed. Other keys are
    ///        left unconsumed.
    bool onKeyboard(const KeyboardEvent& event) override;
};

} // namespace Aello::GUI
