/**
 * @file ScrollBar.hpp
 * @author Shodan
 * @brief A vertical drag-to-scroll track and thumb
 * @version 0.1
 * @date 2026-08-12
 *
 * @copyright Copyright (c) 2026
 *
 */

#pragma once

#include "Aello_GUI/Core/IWidget.hpp"
#include "Aello_GUI/Layout/BoxSizer.hpp" // for Orientation

#include <Aello/Renderer/Renderables/ScreenQuadRenderable.hpp>

#include <glm/glm.hpp>

#include <functional>
#include <memory>

namespace Aello::GUI {

class Canvas;

/// @brief A vertical or horizontal scrollbar: a track quad spanning this
/// widget's whole rect, plus a
///        draggable thumb quad sized by the visible fraction of content and
///        positioned by the current scroll position
/// @details Aello_GUI has no clip/viewport widget (see Window's own
/// minimize/Panel's own
///          doc comments) - this control doesn't clip anything itself, it's
///          purely an input+visual primitive a container (e.g. a log view)
///          reads getPosition()/ getVisibleFraction() from to decide which
///          slice of its own content to show, the same "virtualized row pool"
///          approach a list box uses instead of moving real content geometry.
///
///          Dragging the thumb follows the same "defer to onUpdate(), never
///          rebuild on a raw cursor-move event" discipline
///          Window::onCursorMove()'s own doc comment established for window
///          dragging - IPipeline::destroyVertexBuffer() blocks on GPU idle (see
///          its own doc comment), so rebuilding the thumb's quad on every raw
///          mouse-move message during a fast drag would stutter exactly the way
///          an un-throttled window drag once did.
///
///          The thumb's size/position/drag math all runs along whichever axis
///          `mOrientation` names ("main axis") - the cross axis always just
///          fills this widget's own rect. The thumb's main-axis size is
///          floor-clamped to kMinThumbSizePx but also ceiling-clamped to the
///          track's own main-axis size (via sequential max-then-min, not
///          std::clamp, since a track thinner than kMinThumbSizePx - e.g. a
///          horizontal bar given a short rect - would otherwise violate
///          std::clamp's lo<=hi precondition).
class ScrollBar : public IWidget {
private:
    static constexpr float kMinThumbSizePx = 20.0f;
    static constexpr float kWheelStepFraction = 0.08f; ///< Position change per wheel notch

    Orientation mOrientation;

    glm::vec4 mTrackColor{0.15f, 0.15f, 0.18f, 1.0f};
    glm::vec4 mThumbColor{0.4f, 0.4f, 0.48f, 1.0f};
    glm::vec4 mThumbHoverColor{0.5f, 0.5f, 0.58f, 1.0f};
    glm::vec4 mThumbPressedColor{0.6f, 0.6f, 0.68f, 1.0f};

    std::unique_ptr<RScreenQuad> mTrackQuad;
    std::unique_ptr<RScreenQuad> mThumbQuad;

    /// @brief Thumb height as a fraction of the track (visibleItems /
    /// totalItems),
    ///        clamped so the thumb never shrinks below kMinThumbSizePx
    float mVisibleFraction = 1.0f;

    /// @brief Thumb top position, 0 (top of travel) .. 1 (bottom of travel)
    float mPosition = 0.0f;

    bool mHovered = false;
    bool mDragging = false;
    float mDragGrabOffsetPx = 0.0f; ///< cursor-to-thumb-top offset recorded at press

    /// @brief Deferred to the next onUpdate() rather than applied directly from
    ///        onCursorMove() - see this class's own doc comment
    bool mHasPendingPosition = false;
    float mPendingPosition = 0.0f;

    std::function<void(float)> mOnScroll;

    /// @brief Captured in onAttach() - needed by setRect()/rebuildThumb() to
    /// rebuild
    ///        this scrollbar's quads if moved/scrolled after it's already
    ///        attached
    Canvas* mCanvas = nullptr;
    IRenderer* mRenderer = nullptr;

    /// @brief Get the thumb's current pixel-space rect, derived from mRect/
    ///        mVisibleFraction/mPosition
    Rect getThumbRect() const;

    /// @brief (Re)build the track quad at this scrollbar's current rect
    void rebuildTrack();

    /// @brief (Re)build the thumb quad at its current computed rect - separate
    /// from
    ///        rebuildTrack() since the thumb moves far more often than the track
    ///        resizes
    void rebuildThumb();

    /// @brief Clamp and apply a new position immediately (used by track-click
    /// paging,
    ///        which is a single discrete action, not a per-frame drag)
    void applyPosition(float position);

public:
    /// @brief Construct a scrollbar
    /// @param orientation Which axis the thumb moves/sizes along - Vertical
    ///                    (default) for a right-docked scrollbar, Horizontal
    ///                    for a bottom-docked one
    /// @param visibleFraction The initial visible fraction (see
    /// setVisibleFraction())
    explicit ScrollBar(Orientation orientation = Orientation::Vertical, float visibleFraction = 1.0f);

    /// @brief Set the thumb's size as a fraction of the track (visibleItems /
    /// totalItems)
    /// @details Call whenever the underlying content's total/visible item counts
    /// change -
    ///          e.g. a log view whose entry count grows. Clamped to (0, 1]; the
    ///          thumb itself is additionally floor-clamped to kMinThumbSizePx so
    ///          it stays grabbable even for a very long list.
    /// @param fraction The new visible fraction
    void setVisibleFraction(float fraction);

    /// @brief Get the current visible fraction (see setVisibleFraction())
    float getVisibleFraction() const {
        return mVisibleFraction;
    }

    /// @brief Set the scroll position directly (0..1), without invoking onScroll
    /// @details For programmatic scrolling (e.g. "snap back to bottom on new
    /// content")
    ///          rather than user dragging - see this class's own doc comment on
    ///          why a drag itself goes through the deferred onUpdate() path
    ///          instead.
    /// @param position The new position, clamped to [0, 1]
    void setPosition(float position);

    /// @brief Get the current scroll position (see setPosition())
    float getPosition() const {
        return mPosition;
    }

    /// @brief Set the callback invoked (on the main thread, at most once per
    /// frame) when
    ///        the user changes the scroll position by dragging, paging, or
    ///        wheeling
    /// @param callback The callback to invoke, given the new 0..1 position
    void setOnScroll(std::function<void(float)> callback) {
        mOnScroll = std::move(callback);
    }

    /// @brief Reposition/resize this scrollbar, rebuilding its track/thumb if
    /// attached
    void setRect(const Rect& rect) override;

    /// @brief Build this scrollbar's track and thumb quads at their current rects
    void onAttach(Canvas& canvas, IRenderer& renderer) override;

    /// @brief Destroy this scrollbar's track and thumb quads
    void onDetach(IRenderer& renderer) override;

    /// @brief Apply any pending drag position (see this class's own doc comment)
    void onUpdate(float deltaTime) override;

    /// @brief Draw the track, then the thumb (tinted by hover/pressed state)
    void onPaint(Canvas& canvas, IRenderer& renderer) override;

    /// @brief Track whether the cursor is currently hovering the thumb
    bool onCursorMove(const glm::vec2& pointPx, const CursorEvent& event, IInputContext& input) override;

    /// @brief Start a thumb drag, or page-jump on a track click outside the thumb
    bool onMouseButton(const glm::vec2& pointPx, const MouseButtonEvent& event, IInputContext& input) override;

    /// @brief Nudge the position by a fixed step per wheel notch
    bool onMouseScroll(const glm::vec2& pointPx, const MouseScrollEvent& event, IInputContext& input) override;
};

} // namespace Aello::GUI
