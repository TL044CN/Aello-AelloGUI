/**
 * @file AssetPreviewViewportWidget.hpp
 * @author Shodan
 * @brief Widget displaying an AssetPreviewLayer's live render target, driving its orbit camera
 * @version 0.1
 * @date 2026-08-18
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include "Aello_GUI/Debug/AssetPreviewLayer.hpp"
#include "Aello_GUI/Debug/TexturePreviewWidget.hpp"

#include <memory>

namespace Aello::GUI {

/// @brief Displays AssetPreviewLayer::getRenderTarget()'s texture as a screen-space quad
///        (via an owned TexturePreviewWidget - see its BindFn's own doc comment) and
///        forwards drag/scroll input into the layer's OrbitCameraController: left-drag
///        orbits (Object3D mode only), right-drag pans (every mode), scroll zooms
/// @details The bound texture is refreshed in place by the layer every frame
///          (its BindFn returns nullptr - no ownership needed).
class AssetPreviewViewportWidget : public IWidget {
private:
    std::unique_ptr<TexturePreviewWidget> mThumbnail;
    AssetPreviewLayer& mLayer;

    bool mDragging = false;
    bool mPanning = false;
    bool mHasLastCursorPos = false;
    glm::vec2 mLastCursorPx{0.0f};

public:
    /// @param size This widget's fixed size
    /// @param layer The layer to display/drive - must outlive this widget
    AssetPreviewViewportWidget(const glm::vec2& size, AssetPreviewLayer& layer);

    glm::vec2 getMinSize() const override {
        return mThumbnail->getMinSize();
    }

    void setRect(const Rect& rect) override;
    void onAttach(Canvas& canvas, IRenderer& renderer) override;
    void onDetach(IRenderer& renderer) override;
    void onPaint(Canvas& canvas, IRenderer& renderer) override;

    /// @brief Track the cursor for delta computation, and apply the active drag (orbit or
    ///        pan) if any
    bool onCursorMove(const glm::vec2& pointPx, const CursorEvent& event, IInputContext& input) override;

    /// @brief Start/stop an orbit-drag (left button, Object3D mode only) or a pan-drag
    ///        (right button, every mode)
    bool onMouseButton(const glm::vec2& pointPx, const MouseButtonEvent& event, IInputContext& input) override;

    /// @brief Zoom the orbit camera while hovered
    bool onMouseScroll(const glm::vec2& pointPx, const MouseScrollEvent& event, IInputContext& input) override;
};

} // namespace Aello::GUI
