/**
 * @file Window.hpp
 * @author Shodan
 * @brief A Panel with a draggable title bar and a close button
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#pragma once

#include "Aello_GUI/Containers/Panel.hpp"

#include <Aello/Renderer/Renderables/ScreenQuadRenderable.hpp>
#include <Aello/Renderer/Renderables/TextRenderable.hpp>
#include <Aello/Resource/IFontAsset.hpp>

#include <functional>
#include <memory>
#include <string>

namespace Aello::GUI {

/// @brief A Panel with a draggable title bar and a close button
/// @details While dragging, the window appears is captured into a texture. The content
///          is not repainted until the drag ends. Content children that change during a
///          drag do not update visibly.
/// @ingroup cpp_api
class Window : public Panel {
private:
    static constexpr float kTitleBarHeightPx = 28.0f;
    static constexpr float kCloseButtonSizePx = 18.0f;
    static constexpr float kMinimizeButtonSizePx = 18.0f;
    static constexpr float kTitleBarPaddingPx = 6.0f;

    std::shared_ptr<IFontAsset> mFont;
    std::string mTitle;

    glm::vec4 mTitleBarColor{0.08f, 0.08f, 0.1f, 1.0f};
    glm::vec4 mCloseButtonColor{0.5f, 0.2f, 0.2f, 1.0f};
    glm::vec4 mCloseButtonHoverColor{0.7f, 0.25f, 0.25f, 1.0f};
    glm::vec4 mMinimizeButtonColor{0.3f, 0.3f, 0.36f, 1.0f};
    glm::vec4 mMinimizeButtonHoverColor{0.4f, 0.4f, 0.48f, 1.0f};
    glm::vec4 mTitleTextColor{1.0f, 1.0f, 1.0f, 1.0f};

    std::unique_ptr<RScreenQuad> mTitleBarQuad;
    std::unique_ptr<RScreenQuad> mCloseButtonQuad;
    std::unique_ptr<RScreenQuad> mMinimizeButtonQuad;
    std::unique_ptr<RText> mTitleText;

    bool mDragging = false;
    glm::vec2 mDragOffset{0.0f, 0.0f};

    glm::vec2 mPendingDragPosition{0.0f, 0.0f};
    bool mHasPendingDragMove = false;

    bool mDragHasMoved = false;

    bool mClosePressed = false;
    bool mCloseHovered = false;

    bool mMinimizePressed = false;
    bool mMinimizeHovered = false;

    bool mMinimized = false; ///< True if collapsed to title bar only
    Rect mExpandedRect;      ///< Restored when un-minimized

    std::function<void()> mOnClose;

    bool mCaptureRequested = false; ///< Set at drag-start, cleared after capture
    bool mFrozen = false;           ///< True while drag freeze is active

    std::shared_ptr<IRenderTarget> mCaptureRenderTarget;
    std::unique_ptr<RScreenQuad> mDragQuad;

    glm::vec2 mDragQuadOffsetPx{0.0f, 0.0f}; ///< Cursor delta during frozen drag

    Rect getTitleBarRect() const;
    Rect getCloseButtonRect() const;
    Rect getMinimizeButtonRect() const;

    void rebuildQuads();
    void rebuildTitleText();
    void toggleMinimize();

public:
    /// @brief Create a window with the given font, title, and content background color
    /// @param font The font to render the title with. Must outlive this window.
    /// @param title The title bar text
    /// @param backgroundColor The content background color (RGBA)
    Window(std::shared_ptr<IFontAsset> font, std::string title,
           const glm::vec4& backgroundColor = glm::vec4(0.12f, 0.12f, 0.16f, 0.95f));

    /// @brief Set the callback invoked when the close button is clicked
    /// @param callback The callback function
    void setOnClose(std::function<void()> callback);

    /// @brief Get the area below the title bar where children are laid out
    Rect getContentRect() const override;

    /// @brief Rebuild the window geometry after resizing
    void setRect(const Rect& rect) override;

    /// @brief Build the window's background, content, title bar, and buttons
    void onAttach(Canvas& canvas, IRenderer& renderer) override;

    /// @brief Destroy the window's chrome and content
    void onDetach(IRenderer& renderer) override;

    /// @brief Apply pending drag moves or update the drag freeze offset
    void onUpdate(float deltaTime) override;

    /// @brief Paint the window, or its frozen drag representation if dragging
    void onPaint(Canvas& canvas, IRenderer& renderer) override;

    /// @brief Track close-button hover and record drag movement
    bool onCursorMove(const glm::vec2& pointPx, const CursorEvent& event, IInputContext& input) override;

    /// @brief Start a title-bar drag or process a close-button press
    bool onMouseButton(const glm::vec2& pointPx, const MouseButtonEvent& event, IInputContext& input) override;

    /// @brief Whether to freeze the window's appearance for drag optimization
    bool needsFreezeCapture() const override;

    /// @brief Capture the window's appearance into a texture for drag-dragging
    void performFreezeCapture(Canvas& canvas, IRenderer& renderer) override;
};

} // namespace Aello::GUI
