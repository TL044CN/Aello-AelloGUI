/**
 * @file Slider.cpp
 * @author Shodan
 * @brief Implementation of Slider
 * @version 0.1
 * @date 2026-08-13
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "Aello_GUI/Controls/Slider.hpp"
#include "Aello_GUI/Core/Canvas.hpp"

#include <Aello/Renderer/IPipeline.hpp>
#include <Aello/Renderer/IRenderer.hpp>

#include <GLFW/glfw3.h>

#include <algorithm>

namespace Aello::GUI {

Slider::Slider(double initialValue, double step, double min, double max)
    : mValue(std::clamp(initialValue, min, max)), mMin(min), mMax(max), mStep(step) {}

double Slider::getValue() const {
    return mValue;
}

void Slider::setValue(double value) {
    applyValue(value, false);
}

void Slider::setOnChange(std::function<void(double)> callback) {
    mOnChange = std::move(callback);
}

glm::vec2 Slider::getMinSize() const {
    return glm::vec2(120.0f, 20.0f);
}

Rect Slider::getThumbRect() const {
    float travel = mRect.size.x - kThumbWidthPx;
    float fraction = mMax > mMin ? static_cast<float>((mValue - mMin) / (mMax - mMin)) : 0.0f;
    float left = mRect.position.x + fraction * travel;
    return Rect{glm::vec2(left, mRect.position.y), glm::vec2(kThumbWidthPx, mRect.size.y)};
}

Rect Slider::getFillRect() const {
    Rect thumb = getThumbRect();
    float fillWidth = (thumb.position.x + thumb.size.x * 0.5f) - mRect.position.x;
    return Rect{mRect.position, glm::vec2(fillWidth, mRect.size.y)};
}

void Slider::rebuildTrack() {
    if (not mCanvas || not mRenderer) return;

    if (mTrackQuad) mTrackQuad->onDestroy(*mRenderer);
    mTrackQuad = mCanvas->makeRect(mRect);
    mTrackQuad->onInit(*mRenderer);
}

void Slider::rebuildFill() {
    if (not mCanvas || not mRenderer) return;

    if (mFillQuad) mFillQuad->onDestroy(*mRenderer);
    mFillQuad = mCanvas->makeRect(getFillRect());
    mFillQuad->onInit(*mRenderer);
}

void Slider::rebuildThumb() {
    if (not mCanvas || not mRenderer) return;

    if (mThumbQuad) mThumbQuad->onDestroy(*mRenderer);
    mThumbQuad = mCanvas->makeRect(getThumbRect());
    mThumbQuad->onInit(*mRenderer);
}

void Slider::applyValue(double value, bool notify) {
    value = std::clamp(value, mMin, mMax);
    if (value == mValue) return;
    mValue = value;
    rebuildFill();
    rebuildThumb();
    if (notify && mOnChange) mOnChange(mValue);
}

void Slider::setRect(const Rect& rect) {
    IWidget::setRect(rect);
    rebuildTrack();
    rebuildFill();
    rebuildThumb();
}

void Slider::onAttach(Canvas& canvas, IRenderer& renderer) {
    mCanvas = &canvas;
    mRenderer = &renderer;
    rebuildTrack();
    rebuildFill();
    rebuildThumb();
    IWidget::onAttach(canvas, renderer);
}

void Slider::onDetach(IRenderer& renderer) {
    if (mThumbQuad) {
        mThumbQuad->onDestroy(renderer);
        mThumbQuad.reset();
    }
    if (mFillQuad) {
        mFillQuad->onDestroy(renderer);
        mFillQuad.reset();
    }
    if (mTrackQuad) {
        mTrackQuad->onDestroy(renderer);
        mTrackQuad.reset();
    }
    mCanvas = nullptr;
    mRenderer = nullptr;
    IWidget::onDetach(renderer);
}

void Slider::onUpdate(float deltaTime) {
    IWidget::onUpdate(deltaTime);

    if (mHasPendingValue) {
        mHasPendingValue = false;
        applyValue(mPendingValue, true);
    }
}

void Slider::onPaint(Canvas& canvas, IRenderer& renderer) {
    if (not isVisible()) return;

    auto& solidPipeline = canvas.getSolidPipeline();
    solidPipeline.bind(renderer);
    solidPipeline.setPushConstant<glm::vec4>("color", mTrackColor);
    solidPipeline.pushConstants();
    mTrackQuad->onRender(solidPipeline);

    solidPipeline.setPushConstant<glm::vec4>("color", mFillColor);
    solidPipeline.pushConstants();
    mFillQuad->onRender(solidPipeline);

    glm::vec4 thumbColor = mDragging ? mThumbPressedColor : (mHovered ? mThumbHoverColor : mThumbColor);
    solidPipeline.setPushConstant<glm::vec4>("color", thumbColor);
    solidPipeline.pushConstants();
    mThumbQuad->onRender(solidPipeline);
    solidPipeline.unbind(renderer);

    IWidget::onPaint(canvas, renderer);
}

bool Slider::onCursorMove(const glm::vec2& pointPx, const CursorEvent& event, IInputContext& input) {
    if (not isVisible() || not isEnabled()) {
        mHovered = false;
        return false;
    }

    if (mDragging) {
        float travel = mRect.size.x - getThumbRect().size.x;
        float newLeft = pointPx.x - mDragGrabOffsetPx;
        float fraction = travel > 0.0f ? (newLeft - mRect.position.x) / travel : 0.0f;
        fraction = std::clamp(fraction, 0.0f, 1.0f);
        mPendingValue = mMin + static_cast<double>(fraction) * (mMax - mMin);
        mHasPendingValue = true;
        return true;
    }

    mHovered = getThumbRect().contains(pointPx);
    return false;
}

bool Slider::onMouseButton(const glm::vec2& pointPx, const MouseButtonEvent& event, IInputContext& input) {
    if (not isVisible() || not isEnabled()) return false;
    if (event.getButton() != GLFW_MOUSE_BUTTON_LEFT) return false;

    if (event.getAction() == GLFW_PRESS) {
        if (not mRect.contains(pointPx)) return false;

        Rect thumbRect = getThumbRect();
        if (thumbRect.contains(pointPx)) {
            mDragGrabOffsetPx = pointPx.x - thumbRect.position.x;
        } else {
            // Track click outside the thumb - jump straight to the click point (grab
            // offset centers the thumb under the cursor), unlike ScrollBar's own
            // track click, which only pages one visible-fraction toward it: a
            // slider's track represents the value axis directly, so jumping to the
            // click is the expected "set it to here" behavior rather than a stepped
            // nudge.
            mDragGrabOffsetPx = thumbRect.size.x * 0.5f;
        }

        mDragging = true;
        float travel = mRect.size.x - thumbRect.size.x;
        float newLeft = pointPx.x - mDragGrabOffsetPx;
        float fraction = travel > 0.0f ? (newLeft - mRect.position.x) / travel : 0.0f;
        applyValue(mMin + static_cast<double>(std::clamp(fraction, 0.0f, 1.0f)) * (mMax - mMin), true);

        input.captureMouse(this);
        return true;
    }

    if (event.getAction() == GLFW_RELEASE) {
        if (not mDragging) return false;
        mDragging = false;
        input.releaseMouse();
        return true;
    }

    return false;
}

bool Slider::onMouseScroll(const glm::vec2& pointPx, const MouseScrollEvent& event, IInputContext& input) {
    if (not isVisible() || not isEnabled()) return false;
    if (not mRect.contains(pointPx)) return false;

    applyValue(mValue + event.getOffsetY() * mStep, true);
    return true;
}

} // namespace Aello::GUI
