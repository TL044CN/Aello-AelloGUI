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

/// @brief A Panel with a title bar (draggable, titled) and a close button
/// @details Dragging (press+move on the title bar, away from the close button) needs to
///          reposition this window's chrome every frame, but rebuilding is expensive
///          (Aello::RScreenQuad's onDestroy() blocks on GPU idle - see
///          Aello::IPipeline::destroyVertexBuffer()'s own doc comment - and
///          Aello::RText rebuilds ONE such quad per glyph). Two things keep that cost
///          under control:
///          - onCursorMove() only records the drag's latest pointer position; the actual
///            rebuild happens once per onUpdate() (i.e. once per rendered frame), not
///            once per raw cursor-move event - GLFW/the OS can report cursor movement far
///            more often than frames render, and rebuilding synchronously on every one of
///            those would multiply the already-expensive rebuild by however many events
///            arrived between frames.
///          - The title TEXT specifically is skipped during the drag (hidden in
///            onPaint() rather than kept in a stale position) and only rebuilt once, at
///            its final position, when the drag ends - it's by far the most expensive
///            piece (multiple quads, one per glyph) for something that's purely cosmetic
///            mid-drag. The background/title bar/close button quads (three single-quad
///            rebuilds) still update every frame, so the window itself tracks the cursor
///            smoothly.
///
///          Content children (added via Panel::addChild(), optionally through a sizer -
///          see getContentRect()) move with the window too: the drag applies via
///          IWidget::translate(), which recursively shifts every descendant's rect (not
///          just this window's own) and lets each one rebuild whatever rect-derived GPU
///          resources it owns. That means a window with many/text-heavy children pays a
///          rebuild per child per drag-frame - same "once per onUpdate(), not once per
///          raw event" throttling as this window's own chrome above, just multiplied by
///          however many descendants it has. Fine for the handful of widgets a typical
///          window holds; a much larger content subtree could reintroduce drag stutter.
///          If that's ever measured as a real problem, the fix is a push-constant
///          translation offset in Aello_GUI's own bundled vertex shader (so a drag only
///          ever updates one push-constant value per draw instead of rebuilding
///          geometry) - not attempted yet since it requires every pipeline's vertex AND
///          fragment shaders to declare a byte-identical combined push-constant struct
///          (confirmed via the engine's own VulkanPipeline.cpp reflection code, which
///          does NOT merge two independently-declared blocks - see that same file's
///          PointShadowPushConstants/MarkerConstants shaders for the pattern that DOES work).
class Window : public Panel {
private:
    static constexpr float kTitleBarHeightPx = 28.0f;
    static constexpr float kCloseButtonSizePx = 18.0f;
    static constexpr float kTitleBarPaddingPx = 6.0f;

    std::shared_ptr<IFontAsset> mFont;
    std::string mTitle;

    glm::vec4 mTitleBarColor{0.08f, 0.08f, 0.1f, 1.0f};
    glm::vec4 mCloseButtonColor{0.5f, 0.2f, 0.2f, 1.0f};
    glm::vec4 mCloseButtonHoverColor{0.7f, 0.25f, 0.25f, 1.0f};
    glm::vec4 mTitleTextColor{1.0f, 1.0f, 1.0f, 1.0f};

    std::unique_ptr<RScreenQuad> mTitleBarQuad;
    std::unique_ptr<RScreenQuad> mCloseButtonQuad;
    std::unique_ptr<RText> mTitleText;

    bool mDragging = false;
    glm::vec2 mDragOffset{0.0f, 0.0f};

    /// @brief The drag's latest target position, applied (and cleared) once by the next
    ///        onUpdate() - see this class's own doc comment on why this is deferred
    ///        rather than applied directly from onCursorMove()
    glm::vec2 mPendingDragPosition{0.0f, 0.0f};
    bool mHasPendingDragMove = false;

    bool mClosePressed = false;
    bool mCloseHovered = false;

    std::function<void()> mOnClose;

    Rect getTitleBarRect() const;
    Rect getCloseButtonRect() const;

    /// @brief (Re)build the title bar/close button quads at their current rects -
    ///        cheap (two single quads), safe to call every frame during a drag
    void rebuildQuads();

    /// @brief (Re)build the title text at its current position - expensive (one quad
    ///        per glyph), deliberately NOT called on every drag frame, see this class's
    ///        own doc comment
    void rebuildTitleText();

public:
    /// @brief Construct a window
    /// @param font The font to render the title with - must outlive this window
    /// @param title The window's title bar text
    /// @param backgroundColor The window's content-area background color (RGBA)
    Window(std::shared_ptr<IFontAsset> font, std::string title,
           const glm::vec4& backgroundColor = glm::vec4(0.12f, 0.12f, 0.16f, 0.95f));

    /// @brief Set the callback invoked when this window's close button is clicked
    /// @param callback The callback to invoke
    void setOnClose(std::function<void()> callback) {
        mOnClose = std::move(callback);
    }

    /// @brief Get the area below the title bar - where content children are laid out
    Rect getContentRect() const override;

    /// @brief Reposition this window, rebuilding its background/title bar/close button -
    ///        rebuilding the title text too, UNLESS a drag is in progress (see this
    ///        class's own doc comment)
    void setRect(const Rect& rect) override;

    /// @brief Build this window's background/content (via Panel::onAttach()) plus its
    ///        title bar, close button, and title text
    void onAttach(Canvas& canvas, IRenderer& renderer) override;

    /// @brief Destroy this window's title bar/close button/title text, then its
    ///        background/content (via Panel::onDetach())
    void onDetach(IRenderer& renderer) override;

    /// @brief Apply this frame's pending drag move (if any), then update children
    void onUpdate(float deltaTime) override;

    /// @brief Paint this window's background/content, then its title bar chrome on top -
    ///        the title text is skipped while a drag is in progress (see this class's
    ///        own doc comment)
    void onPaint(Canvas& canvas, IRenderer& renderer) override;

    /// @brief Track close-button hover, and record an in-progress drag's latest position
    ///        (applied by the next onUpdate(), not immediately - see this class's own
    ///        doc comment)
    bool onCursorMove(const glm::vec2& pointPx, const CursorEvent& event, IInputContext& input) override;

    /// @brief Start a title-bar drag or a close-button press, or fall through to content
    bool onMouseButton(const glm::vec2& pointPx, const MouseButtonEvent& event, IInputContext& input) override;
};

} // namespace Aello::GUI
