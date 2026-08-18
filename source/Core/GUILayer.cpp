/**
 * @file GUILayer.cpp
 * @author Shodan
 * @brief Implementation of GUILayer
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "Aello_GUI/Core/GUILayer.hpp"

#include <Aello/Event/WindowResizeEvent.hpp>

#include <GLFW/glfw3.h>

#include <algorithm>
#include <ranges>

namespace Aello::GUI {

GUILayer::GUILayer(uint32_t windowWidth, uint32_t windowHeight, std::shared_ptr<IFontAsset> defaultFont)
    : mWindowWidth(windowWidth), mWindowHeight(windowHeight), mDefaultFont(std::move(defaultFont)) {}

IWidget* GUILayer::addWidget(std::unique_ptr<IWidget> widget) {
    IWidget* ptr = widget.get();
    mRoots.push_back(std::move(widget));
    return ptr;
}

void GUILayer::onAttach(Aello::IRenderer& renderer) {
    mRenderer = &renderer;
    mCanvas.init(renderer, mWindowWidth, mWindowHeight, *mDefaultFont);
    for (auto& root : mRoots)
        root->onAttach(mCanvas, renderer);
}

void GUILayer::onDetach() {
    if (not mRenderer) return;
    for (auto& root : mRoots)
        root->onDetach(*mRenderer);
}

void GUILayer::onDestroy(Aello::IRenderer& /*renderer*/) {
    onDetach();
}

void GUILayer::onRender(Aello::IRenderer& renderer) {
    for (auto& root : mRoots)
        root->onPaint(mCanvas, renderer);
}

void GUILayer::onUpdate(float deltaTime, Aello::IRenderer& renderer) {
    if (mResizePending) {
        mResizePending = false;
        mCanvas.resize(mWindowWidth, mWindowHeight);

        // Every widget's already-built GPU geometry was baked against the old
        // pixel<->NDC conversion - translate({0,0}) forces setRect() to re-run (and
        // recurses into every descendant) without actually moving anything, which is
        // exactly "rebuild against the now-current Canvas conversion" - see
        // IWidget::setRect()'s own doc comment.
        for (auto& root : mRoots)
            root->translate(glm::vec2(0.0f));
    }

    for (auto& root : mRoots)
        root->onUpdate(deltaTime);
}

void GUILayer::onShadowPass(Aello::IRenderer& renderer) {
    for (auto& root : mRoots) {
        root->forEachCaptureRequest([&](IWidget& widget) {
            widget.performFreezeCapture(mCanvas, renderer);
        });
    }
}

bool GUILayer::onCursorMove(const Aello::CursorEvent& event) {
    mLastCursorX = event.getXPos();
    mLastCursorY = event.getYPos();
    mHasLastCursorPos = true;

    glm::vec2 point(static_cast<float>(mLastCursorX), static_cast<float>(mLastCursorY));

    // While a widget holds capture, it gets every cursor move regardless of where the
    // cursor actually is (that's the whole point - a fast drag can easily outrun the
    // captured widget's own bounds) - and this layer unconditionally reports the event
    // as consumed, so nothing beneath it (e.g. an orbit camera controller) fights it for
    // the same drag.
    if (mCapturedWidget) {
        mCapturedWidget->onCursorMove(point, event, *this);
        return true;
    }

    for (auto& root : std::views::reverse(mRoots)) {
        if (root->onCursorMove(point, event, *this)) return true;
    }
    return false;
}

bool GUILayer::onMouseButton(const Aello::MouseButtonEvent& event) {
    if (not mHasLastCursorPos) return false;

    glm::vec2 point(static_cast<float>(mLastCursorX), static_cast<float>(mLastCursorY));

    if (mCapturedWidget) {
        mCapturedWidget->onMouseButton(point, event, *this);
        return true;
    }

    // A press landing outside the focused widget clears focus BEFORE normal dispatch,
    // so "click elsewhere to stop typing" works without every widget needing to
    // implement it - whatever actually gets clicked (if anything) can still call
    // requestFocus() itself from its own onMouseButton() right afterward.
    if (event.getAction() == GLFW_PRESS && mFocusedWidget && not mFocusedWidget->hitTest(point)) {
        clearFocus();
    }

    for (auto& root : std::views::reverse(mRoots)) {
        if (root->onMouseButton(point, event, *this)) return true;
    }
    return false;
}

bool GUILayer::onMouseScroll(const Aello::MouseScrollEvent& event) {
    if (not mHasLastCursorPos) return false;

    glm::vec2 point(static_cast<float>(mLastCursorX), static_cast<float>(mLastCursorY));

    if (mCapturedWidget) {
        mCapturedWidget->onMouseScroll(point, event, *this);
        return true;
    }

    for (auto& root : std::views::reverse(mRoots)) {
        if (root->onMouseScroll(point, event, *this)) return true;
    }
    return false;
}

bool GUILayer::onKeyboard(const Aello::KeyboardEvent& event) {
    if (not mFocusedWidget || not mFocusedWidget->isVisible()) return false;
    return mFocusedWidget->onKeyboard(event);
}

bool GUILayer::onChar(const Aello::CharEvent& event) {
    if (not mFocusedWidget || not mFocusedWidget->isVisible()) return false;
    return mFocusedWidget->onChar(event);
}

bool GUILayer::onWindowResize(const Aello::WindowResizeEvent& event) {
    // Deliberately cheap - a live border-drag can fire this many times per second;
    // the actual Canvas/widget rebuild is deferred to onUpdate() - see
    // mResizePending's own doc comment.
    auto [width, height] = event.getNewDimensions();
    mWindowWidth = static_cast<uint32_t>(width);
    mWindowHeight = static_cast<uint32_t>(height);
    mResizePending = true;
    return false;
}

void GUILayer::captureMouse(IWidget* widget) {
    mCapturedWidget = widget;
}

void GUILayer::releaseMouse() {
    mCapturedWidget = nullptr;
}

IWidget* GUILayer::getCapturedWidget() const {
    return mCapturedWidget;
}

void GUILayer::bringToFront(IWidget* rootWidget) {
    for (auto it = mRoots.begin(); it != mRoots.end(); ++it) {
        if (it->get() != rootWidget) continue;
        std::rotate(it, it + 1, mRoots.end());
        return;
    }
}

void GUILayer::requestFocus(IWidget* widget) {
    if (mFocusedWidget == widget) return;
    if (mFocusedWidget) mFocusedWidget->onFocusLost();
    mFocusedWidget = widget;
    if (mFocusedWidget) mFocusedWidget->onFocusGained();
}

void GUILayer::clearFocus() {
    if (not mFocusedWidget) return;
    mFocusedWidget->onFocusLost();
    mFocusedWidget = nullptr;
}

IWidget* GUILayer::getFocusedWidget() const {
    return mFocusedWidget;
}

} // namespace Aello::GUI
