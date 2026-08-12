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
/// @details Dragging (press+move on the title bar, away from the close button)
/// used to
///          reposition this window's whole subtree every frame via
///          IWidget::translate(), which recursively rebuilds every descendant's
///          GPU geometry (Aello::RScreenQuad /Aello::RText
///          rebuild-on-setRect(), each blocking on GPU idle - see
///          Aello::IPipeline::destroyVertexBuffer()'s own doc comment) - a
///          real, visible stutter for any window with more than a couple of
///          children. Dragging now works very differently:
///          - **Drag start**: this window requests an offscreen
///          appearance-capture (see
///            needsFreezeCapture()/performFreezeCapture()) - the real subtree
///            is painted ONCE into an offscreen texture, then hidden entirely.
///          - **While dragging**: onUpdate() only updates mDragQuadOffsetPx (a
///          push
///            constant, see aello_gui_drag_quad_vert.hlsl) and onPaint() draws
///            a single quad sampling that captured texture - no widget's
///            setRect()/translate() is called, so nothing rebuilds, however
///            many children this window has.
///          - **Drag end**: the real subtree is restored with exactly ONE
///          translate()
///            call at the final position - the same cost a drag's end already
///            paid before this change - then the capture texture/quad are torn
///            down.
///
///          Trade-off (explicitly accepted, not a bug): a content child that
///          changes while this window is frozen (mid-drag) won't visibly update
///          until the drag ends - the captured texture is static by design. A
///          window resized while frozen is out of scope (nothing in this
///          codebase does that today). onCursorMove()'s close-button hover test
///          also reads the pre-drag mRect for the whole freeze duration rather
///          than ~1 frame as before - cosmetic only (hover-highlight color),
///          not worth the extra bookkeeping to fix.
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

    /// @brief The drag's latest target position, applied (and cleared) once by
    /// the next
    ///        onUpdate() - see this class's own doc comment on why this is
    ///        deferred rather than applied directly from onCursorMove()
    glm::vec2 mPendingDragPosition{0.0f, 0.0f};
    bool mHasPendingDragMove = false;

    /// @brief Whether the cursor has moved at all since this drag started -
    /// unlike
    ///        mHasPendingDragMove (which onUpdate() clears every time it consumes
    ///        a move, frozen or not), this stays true for the drag's whole
    ///        remaining duration once set, so onMouseButton's release handler can
    ///        tell "the window actually moved during this drag" apart from "the
    ///        last onUpdate() happened to already consume the only move" - using
    ///        mHasPendingDragMove for that check would wrongly fall back to the
    ///        window's stale pre-drag mRect.position (which is never itself
    ///        updated while frozen - see mDragQuadOffsetPx) almost every time,
    ///        discarding the whole drag.
    bool mDragHasMoved = false;

    bool mClosePressed = false;
    bool mCloseHovered = false;

    bool mMinimizePressed = false;
    bool mMinimizeHovered = false;

    /// @brief True while this window is collapsed to just its title bar - see
    ///        toggleMinimize()
    bool mMinimized = false;

    /// @brief This window's rect immediately before it was minimized, restored
    ///        by toggleMinimize() when un-minimized - only meaningful while
    ///        mMinimized is true
    Rect mExpandedRect;

    std::function<void()> mOnClose;

    /// @brief Set true synchronously at drag-start (onMouseButton); polled by
    ///        needsFreezeCapture(), cleared by performFreezeCapture() once the
    ///        capture has actually happened - see this class's own doc comment
    bool mCaptureRequested = false;

    /// @brief True once performFreezeCapture() has run, until drag-end restores
    /// the
    ///        real subtree - see this class's own doc comment
    bool mFrozen = false;

    std::shared_ptr<IRenderTarget> mCaptureRenderTarget;
    std::unique_ptr<RScreenQuad> mDragQuad;

    /// @brief Cumulative cursor delta since freeze-start, in pixels - pushed as
    ///        aello_gui_drag_quad_vert.hlsl's "offsetNdc" constant every frame
    ///        while frozen
    glm::vec2 mDragQuadOffsetPx{0.0f, 0.0f};

    Rect getTitleBarRect() const;
    Rect getCloseButtonRect() const;

    /// @brief Get the minimize button's rect - immediately left of the close
    ///        button, same size/vertical centering
    Rect getMinimizeButtonRect() const;

    /// @brief (Re)build the title bar/close/minimize button quads at their
    ///        current rects
    void rebuildQuads();

    /// @brief (Re)build the title text at its current position
    void rebuildTitleText();

    /// @brief Toggle between minimized (collapsed to just the title bar, every
    ///        content child hidden) and restored (mExpandedRect, every content
    ///        child visible again)
    /// @details Aello_GUI has no clip/viewport widget (see Panel's own doc
    ///          comment), so shrinking mRect alone would NOT visually hide
    ///          content children - they'd keep painting at their already-built
    ///          absolute positions outside the shrunk background. Explicitly
    ///          toggling each child's visibility is what actually hides them;
    ///          the rect change is only what makes the title bar itself the
    ///          window's whole visible extent.
    void toggleMinimize();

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

    /// @brief Get the area below the title bar - where content children are laid
    /// out
    Rect getContentRect() const override;

    /// @brief Reposition this window, rebuilding its background/title bar/close
    /// button -
    ///        rebuilding the title text too, UNLESS a drag is in progress (see
    ///        this class's own doc comment)
    void setRect(const Rect& rect) override;

    /// @brief Build this window's background/content (via Panel::onAttach()) plus
    /// its
    ///        title bar, close button, and title text
    void onAttach(Canvas& canvas, IRenderer& renderer) override;

    /// @brief Destroy this window's title bar/close button/title text, then its
    ///        background/content (via Panel::onDetach())
    void onDetach(IRenderer& renderer) override;

    /// @brief While frozen, update only the drag-quad's push-constant offset;
    /// otherwise
    ///        apply this frame's pending drag move (if any), then update children
    void onUpdate(float deltaTime) override;

    /// @brief While frozen, draw only the drag quad (the real subtree is entirely
    ///        skipped); otherwise paint this window's background/content, then
    ///        its title bar chrome on top - see this class's own doc comment
    void onPaint(Canvas& canvas, IRenderer& renderer) override;

    /// @brief Track close-button hover, and record an in-progress drag's latest
    /// position
    ///        (applied by the next onUpdate(), not immediately - see this class's
    ///        own doc comment)
    bool onCursorMove(const glm::vec2& pointPx, const CursorEvent& event, IInputContext& input) override;

    /// @brief Start a title-bar drag or a close-button press, or fall through to
    /// content
    bool onMouseButton(const glm::vec2& pointPx, const MouseButtonEvent& event, IInputContext& input) override;

    /// @brief Whether this window wants its appearance captured for drag-freeze
    /// this frame
    bool needsFreezeCapture() const override {
        return mCaptureRequested;
    }

    /// @brief Render this window's current subtree once into an offscreen
    /// texture, then
    ///        switch to painting a single quad sampling it - see this class's own
    ///        doc comment
    void performFreezeCapture(Canvas& canvas, IRenderer& renderer) override;
};

} // namespace Aello::GUI
