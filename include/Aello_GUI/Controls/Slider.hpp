/**
 * @file Slider.hpp
 * @author Shodan
 * @brief A horizontal drag-to-set track, fill, and thumb for a continuous value
 * @version 0.1
 * @date 2026-08-13
 *
 * @copyright Copyright (c) 2026
 *
 */

#pragma once

#include "Aello_GUI/Core/IWidget.hpp"

#include <Aello/Renderer/Renderables/ScreenQuadRenderable.hpp>

#include <glm/glm.hpp>

#include <functional>
#include <memory>

namespace Aello::GUI {

class Canvas;

/// @brief A horizontal slider: a track quad spanning this widget's whole rect,
/// a fill
///        quad from the track's left edge to the thumb, and a draggable thumb
///        quad positioned by the current value's fraction of [min, max]
/// @details Structurally ScrollBar's own track+thumb drag machinery turned
/// sideways -
///          same deferred "apply on the next onUpdate(), never rebuild geometry
///          from a raw cursor-move event" discipline (see ScrollBar's own doc
///          comment for why: IPipeline::destroyVertexBuffer() blocks on GPU
///          idle, so rebuilding on every raw mouse-move message during a fast
///          drag would stutter). Differs from ScrollBar in the two ways that
///          matter for "a value knob" rather than "a viewport position": the
///          thumb is a fixed-width handle rather than one sized by a visible
///          fraction, and clicking the track jumps the thumb straight to the
///          click point instead of paging one page-step toward it.
class Slider : public IWidget {
private:
    static constexpr float kThumbWidthPx = 14.0f;

    glm::vec4 mTrackColor{0.15f, 0.15f, 0.18f, 1.0f};
    glm::vec4 mFillColor{0.35f, 0.55f, 0.85f, 1.0f};
    glm::vec4 mThumbColor{0.4f, 0.4f, 0.48f, 1.0f};
    glm::vec4 mThumbHoverColor{0.5f, 0.5f, 0.58f, 1.0f};
    glm::vec4 mThumbPressedColor{0.6f, 0.6f, 0.68f, 1.0f};

    std::unique_ptr<RScreenQuad> mTrackQuad;
    std::unique_ptr<RScreenQuad> mFillQuad;
    std::unique_ptr<RScreenQuad> mThumbQuad;

    double mValue;
    double mMin;
    double mMax;
    double mStep; ///< Value change per wheel notch (see onMouseScroll())

    bool mHovered = false;
    bool mDragging = false;
    float mDragGrabOffsetPx = 0.0f; ///< cursor-to-thumb-left offset recorded at press

    /// @brief Deferred to the next onUpdate() rather than applied directly from
    ///        onCursorMove() - see this class's own doc comment
    bool mHasPendingValue = false;
    double mPendingValue = 0.0;

    std::function<void(double)> mOnChange;

    /// @brief Captured in onAttach() - needed by setRect()/rebuild*() to rebuild
    /// this
    ///        slider's quads if moved/resized after it's already attached
    Canvas* mCanvas = nullptr;
    IRenderer* mRenderer = nullptr;

    /// @brief Get the thumb's current pixel-space rect, derived from mRect/mValue
    Rect getThumbRect() const;

    /// @brief Get the fill's current pixel-space rect - mRect's left edge to the
    ///        thumb's center
    Rect getFillRect() const;

    /// @brief (Re)build the track quad at this slider's current rect
    void rebuildTrack();

    /// @brief (Re)build the fill quad at its current computed rect
    void rebuildFill();

    /// @brief (Re)build the thumb quad at its current computed rect - separate
    /// from
    ///        rebuildTrack() since the thumb (and fill) move far more often than
    ///        the track resizes
    void rebuildThumb();

    /// @brief Clamp, apply a new value, rebuild the fill/thumb, and (if `notify`)
    ///        invoke mOnChange
    void applyValue(double value, bool notify);

public:
    /// @brief Construct a slider
    /// @param initialValue The starting value, clamped to [min, max]
    /// @param step How much a single wheel notch changes the value by
    /// @param min The minimum value (thumb fully left)
    /// @param max The maximum value (thumb fully right)
    explicit Slider(double initialValue = 0.0, double step = 0.05, double min = 0.0, double max = 1.0);

    /// @brief Get the current value
    double getValue() const {
        return mValue;
    }

    /// @brief Set the value programmatically (clamped to [min, max]), without
    /// invoking
    ///        onChange - mirrors
    ///        ScrollBar::setPosition()/NumberInput::setValue()'s own "direct set
    ///        doesn't fire the callback" convention
    /// @param value The new value
    void setValue(double value) {
        applyValue(value, false);
    }

    /// @brief Set the callback invoked (on the main thread, at most once per
    /// frame)
    ///        when the user changes the value by dragging, clicking the track, or
    ///        wheeling
    /// @param callback The callback to invoke, given the new value
    void setOnChange(std::function<void(double)> callback) {
        mOnChange = std::move(callback);
    }

    glm::vec2 getMinSize() const override {
        return glm::vec2(120.0f, 20.0f);
    }

    /// @brief Reposition/resize this slider, rebuilding its track/fill/thumb if
    /// attached
    void setRect(const Rect& rect) override;

    /// @brief Build this slider's track, fill, and thumb quads at their current
    /// rects
    void onAttach(Canvas& canvas, IRenderer& renderer) override;

    /// @brief Destroy this slider's track, fill, and thumb quads
    void onDetach(IRenderer& renderer) override;

    /// @brief Apply any pending drag value (see this class's own doc comment)
    void onUpdate(float deltaTime) override;

    /// @brief Draw the track, then the fill, then the thumb (tinted by
    /// hover/pressed
    ///        state)
    void onPaint(Canvas& canvas, IRenderer& renderer) override;

    /// @brief Track whether the cursor is currently hovering the thumb
    bool onCursorMove(const glm::vec2& pointPx, const CursorEvent& event, IInputContext& input) override;

    /// @brief Start a thumb drag, or jump the thumb to a track click outside it
    bool onMouseButton(const glm::vec2& pointPx, const MouseButtonEvent& event, IInputContext& input) override;

    /// @brief Nudge the value by a fixed step per wheel notch
    bool onMouseScroll(const glm::vec2& pointPx, const MouseScrollEvent& event, IInputContext& input) override;
};

} // namespace Aello::GUI
