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

/// @brief A horizontal slider with a draggable thumb.
/// @ingroup cpp_api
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
    double mStep;

    bool mHovered = false;
    bool mDragging = false;
    float mDragGrabOffsetPx = 0.0f;

    bool mHasPendingValue = false;
    double mPendingValue = 0.0;

    std::function<void(double)> mOnChange;

    Canvas* mCanvas = nullptr;
    IRenderer* mRenderer = nullptr;

    Rect getThumbRect() const;

    Rect getFillRect() const;

    void rebuildTrack();

    void rebuildFill();

    void rebuildThumb();

    void applyValue(double value, bool notify);

public:
    /// @brief Construct a slider.
    /// @param initialValue The starting value, clamped to [min, max]
    /// @param step Value change per wheel notch
    /// @param min The minimum value
    /// @param max The maximum value
    explicit Slider(double initialValue = 0.0, double step = 0.05, double min = 0.0, double max = 1.0);

    double getValue() const;

    /// @brief Set the value without invoking the change callback.
    void setValue(double value);

    /// @brief Set the callback for value changes.
    void setOnChange(std::function<void(double)> callback);

    glm::vec2 getMinSize() const override;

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
