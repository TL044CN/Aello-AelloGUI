/**
 * @file ScrollBar.cpp
 * @author Shodan
 * @brief Implementation of ScrollBar
 * @version 0.1
 * @date 2026-08-12
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "Aello_GUI/Controls/ScrollBar.hpp"
#include "Aello_GUI/Core/Canvas.hpp"

#include <Aello/Renderer/IPipeline.hpp>
#include <Aello/Renderer/IRenderer.hpp>

#include <GLFW/glfw3.h>

#include <algorithm>

namespace Aello::GUI {

ScrollBar::ScrollBar(Orientation orientation, float visibleFraction)
    : mOrientation(orientation), mVisibleFraction(std::clamp(visibleFraction, 0.0f, 1.0f)) {}

float ScrollBar::getVisibleFraction() const {
    return mVisibleFraction;
}

float ScrollBar::getPosition() const {
    return mPosition;
}

void ScrollBar::setOnScroll(std::function<void(float)> callback) {
    mOnScroll = std::move(callback);
}

Rect ScrollBar::getThumbRect() const {
    bool horizontal = mOrientation == Orientation::Horizontal;
    float trackMain = horizontal ? mRect.size.x : mRect.size.y;
    // Sequential max-then-min, not std::clamp - see this class's own doc comment
    // on why (a track thinner than kMinThumbSizePx would violate std::clamp's
    // lo<=hi precondition).
    float thumbMain = std::min(std::max(trackMain * mVisibleFraction, kMinThumbSizePx), trackMain);
    float travel = trackMain - thumbMain;
    float mainOrigin = (horizontal ? mRect.position.x : mRect.position.y) + mPosition * travel;

    if (horizontal) {
        return Rect{glm::vec2(mainOrigin, mRect.position.y), glm::vec2(thumbMain, mRect.size.y)};
    }
    return Rect{glm::vec2(mRect.position.x, mainOrigin), glm::vec2(mRect.size.x, thumbMain)};
}

void ScrollBar::rebuildTrack() {
    if (not mCanvas || not mRenderer) return;

    if (mTrackQuad) mTrackQuad->onDestroy(*mRenderer);
    mTrackQuad = mCanvas->makeRect(mRect);
    mTrackQuad->onInit(*mRenderer);
}

void ScrollBar::rebuildThumb() {
    if (not mCanvas || not mRenderer) return;

    if (mThumbQuad) mThumbQuad->onDestroy(*mRenderer);
    mThumbQuad = mCanvas->makeRect(getThumbRect());
    mThumbQuad->onInit(*mRenderer);
}

void ScrollBar::applyPosition(float position) {
    position = std::clamp(position, 0.0f, 1.0f);
    if (position == mPosition) return;
    mPosition = position;
    rebuildThumb();
    if (mOnScroll) mOnScroll(mPosition);
}

void ScrollBar::setVisibleFraction(float fraction) {
    fraction = std::clamp(fraction, 0.0f, 1.0f);
    if (fraction == mVisibleFraction) return;
    mVisibleFraction = fraction;
    rebuildThumb();
}

void ScrollBar::setPosition(float position) {
    position = std::clamp(position, 0.0f, 1.0f);
    if (position == mPosition) return;
    mPosition = position;
    rebuildThumb();
}

void ScrollBar::setRect(const Rect& rect) {
    IWidget::setRect(rect);
    rebuildTrack();
    rebuildThumb();
}

void ScrollBar::onAttach(Canvas& canvas, IRenderer& renderer) {
    mCanvas = &canvas;
    mRenderer = &renderer;
    rebuildTrack();
    rebuildThumb();
    IWidget::onAttach(canvas, renderer);
}

void ScrollBar::onDetach(IRenderer& renderer) {
    if (mThumbQuad) {
        mThumbQuad->onDestroy(renderer);
        mThumbQuad.reset();
    }
    if (mTrackQuad) {
        mTrackQuad->onDestroy(renderer);
        mTrackQuad.reset();
    }
    mCanvas = nullptr;
    mRenderer = nullptr;
    IWidget::onDetach(renderer);
}

void ScrollBar::onUpdate(float deltaTime) {
    IWidget::onUpdate(deltaTime);

    if (mHasPendingPosition) {
        mHasPendingPosition = false;
        applyPosition(mPendingPosition);
    }
}

void ScrollBar::onPaint(Canvas& canvas, IRenderer& renderer) {
    if (not isVisible()) return;

    auto& solidPipeline = canvas.getSolidPipeline();
    solidPipeline.bind(renderer);
    solidPipeline.setPushConstant<glm::vec4>("color", mTrackColor);
    solidPipeline.pushConstants();
    mTrackQuad->onRender(solidPipeline);

    glm::vec4 thumbColor = mDragging ? mThumbPressedColor : (mHovered ? mThumbHoverColor : mThumbColor);
    solidPipeline.setPushConstant<glm::vec4>("color", thumbColor);
    solidPipeline.pushConstants();
    mThumbQuad->onRender(solidPipeline);
    solidPipeline.unbind(renderer);

    IWidget::onPaint(canvas, renderer);
}

bool ScrollBar::onCursorMove(const glm::vec2& pointPx, const CursorEvent& event, IInputContext& input) {
    if (not isVisible() || not isEnabled()) {
        mHovered = false;
        return false;
    }

    bool horizontal = mOrientation == Orientation::Horizontal;
    if (mDragging) {
        Rect thumbRect = getThumbRect();
        float trackMain = horizontal ? mRect.size.x : mRect.size.y;
        float thumbMain = horizontal ? thumbRect.size.x : thumbRect.size.y;
        float travel = trackMain - thumbMain;
        float trackOrigin = horizontal ? mRect.position.x : mRect.position.y;
        float pointMain = horizontal ? pointPx.x : pointPx.y;
        float newMain = pointMain - mDragGrabOffsetPx;
        float fraction = travel > 0.0f ? (newMain - trackOrigin) / travel : 0.0f;
        mPendingPosition = std::clamp(fraction, 0.0f, 1.0f);
        mHasPendingPosition = true;
        return true;
    }

    mHovered = getThumbRect().contains(pointPx);
    return false;
}

bool ScrollBar::onMouseButton(const glm::vec2& pointPx, const MouseButtonEvent& event, IInputContext& input) {
    if (not isVisible() || not isEnabled()) return false;
    if (event.getButton() != GLFW_MOUSE_BUTTON_LEFT) return false;

    bool horizontal = mOrientation == Orientation::Horizontal;
    if (event.getAction() == GLFW_PRESS) {
        if (not mRect.contains(pointPx)) return false;

        Rect thumbRect = getThumbRect();
        if (thumbRect.contains(pointPx)) {
            mDragging = true;
            float pointMain = horizontal ? pointPx.x : pointPx.y;
            float thumbOrigin = horizontal ? thumbRect.position.x : thumbRect.position.y;
            mDragGrabOffsetPx = pointMain - thumbOrigin;
            input.captureMouse(this);
            return true;
        }

        // Track click outside the thumb - page one visible-fraction toward the
        // click, same discrete "single action, not a drag" shape as any other
        // button press.
        float pointMain = horizontal ? pointPx.x : pointPx.y;
        float thumbOrigin = horizontal ? thumbRect.position.x : thumbRect.position.y;
        float direction = pointMain < thumbOrigin ? -1.0f : 1.0f;
        applyPosition(mPosition + direction * mVisibleFraction);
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

bool ScrollBar::onMouseScroll(const glm::vec2& pointPx, const MouseScrollEvent& event, IInputContext& input) {
    if (not isVisible() || not isEnabled()) return false;
    if (not mRect.contains(pointPx)) return false;

    applyPosition(mPosition - event.getOffsetY() * kWheelStepFraction);
    return true;
}

} // namespace Aello::GUI
