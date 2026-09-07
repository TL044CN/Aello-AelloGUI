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

/// @brief A vertical or horizontal scrollbar with a draggable thumb.
/// @ingroup cpp_api
class ScrollBar : public IWidget {
private:
    static constexpr float kMinThumbSizePx = 20.0f;
    static constexpr float kWheelStepFraction = 0.08f;

    Orientation mOrientation;

    glm::vec4 mTrackColor{0.15f, 0.15f, 0.18f, 1.0f};
    glm::vec4 mThumbColor{0.4f, 0.4f, 0.48f, 1.0f};
    glm::vec4 mThumbHoverColor{0.5f, 0.5f, 0.58f, 1.0f};
    glm::vec4 mThumbPressedColor{0.6f, 0.6f, 0.68f, 1.0f};

    std::unique_ptr<RScreenQuad> mTrackQuad;
    std::unique_ptr<RScreenQuad> mThumbQuad;

    float mVisibleFraction = 1.0f;

    float mPosition = 0.0f;

    bool mHovered = false;
    bool mDragging = false;
    float mDragGrabOffsetPx = 0.0f;

    bool mHasPendingPosition = false;
    float mPendingPosition = 0.0f;

    std::function<void(float)> mOnScroll;

    Canvas* mCanvas = nullptr;
    IRenderer* mRenderer = nullptr;

    Rect getThumbRect() const;

    void rebuildTrack();

    void rebuildThumb();

    void applyPosition(float position);

public:
    /// @brief Construct a scrollbar.
    /// @param orientation Vertical (default) or Horizontal
    /// @param visibleFraction The initial visible fraction
    explicit ScrollBar(Orientation orientation = Orientation::Vertical, float visibleFraction = 1.0f);

    /// @brief Set the thumb size as a fraction of the track (visible / total).
    void setVisibleFraction(float fraction);

    float getVisibleFraction() const;

    /// @brief Set the scroll position without invoking the scroll callback.
    void setPosition(float position);

    float getPosition() const;

    /// @brief Set the callback for scroll position changes.
    void setOnScroll(std::function<void(float)> callback);

    void setRect(const Rect& rect) override;

    void onAttach(Canvas& canvas, IRenderer& renderer) override;

    void onDetach(IRenderer& renderer) override;

    void onUpdate(float deltaTime) override;

    void onPaint(Canvas& canvas, IRenderer& renderer) override;

    bool onCursorMove(const glm::vec2& pointPx, const CursorEvent& event, IInputContext& input) override;

    bool onMouseButton(const glm::vec2& pointPx, const MouseButtonEvent& event, IInputContext& input) override;

    bool onMouseScroll(const glm::vec2& pointPx, const MouseScrollEvent& event, IInputContext& input) override;
};

} // namespace Aello::GUI
