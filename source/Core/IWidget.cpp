/**
 * @file IWidget.cpp
 * @author Shodan
 * @brief Implementation of the non-abstract IWidget methods
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "Aello_GUI/Core/IWidget.hpp"

#include <ranges>

namespace Aello::GUI {

IWidget* IWidget::addChild(std::unique_ptr<IWidget> child) {
    child->mParent = this;
    IWidget* ptr = child.get();
    mChildren.push_back(std::move(child));
    return ptr;
}

IWidget* IWidget::getParent() const {
    return mParent;
}

const Rect& IWidget::getRect() const {
    return mRect;
}

void IWidget::setRect(const Rect& rect) {
    mRect = rect;
}

void IWidget::translate(const glm::vec2& deltaPx) {
    setRect(Rect{mRect.position + deltaPx, mRect.size});
    for (auto& child : mChildren)
        child->translate(deltaPx);
}

glm::vec2 IWidget::getMinSize() const {
    return mRect.size;
}

void IWidget::setVisible(bool visible) {
    mVisible = visible;
}

bool IWidget::isVisible() const {
    return mVisible;
}

void IWidget::setEnabled(bool enabled) {
    mEnabled = enabled;
}

bool IWidget::isEnabled() const {
    return mEnabled;
}

bool IWidget::hitTest(const glm::vec2& point) const {
    return mVisible && mRect.contains(point);
}

bool IWidget::needsFreezeCapture() const {
    return false;
}

void IWidget::performFreezeCapture(Canvas& /*canvas*/, IRenderer& /*renderer*/) {}

void IWidget::forEachCaptureRequest(const std::function<void(IWidget&)>& visit) {
    if (needsFreezeCapture()) visit(*this);
    for (auto& child : mChildren)
        child->forEachCaptureRequest(visit);
}

bool IWidget::acceptsFocus() const {
    return false;
}

void IWidget::onFocusGained() {}

void IWidget::onFocusLost() {}

void IWidget::onAttach(Canvas& canvas, IRenderer& renderer) {
    for (auto& child : mChildren)
        child->onAttach(canvas, renderer);
}

void IWidget::onDetach(IRenderer& renderer) {
    for (auto& child : mChildren)
        child->onDetach(renderer);
}

void IWidget::onUpdate(float deltaTime) {
    for (auto& child : mChildren)
        child->onUpdate(deltaTime);
}

void IWidget::onPaint(Canvas& canvas, IRenderer& renderer) {
    if (not mVisible) return;
    for (auto& child : mChildren)
        child->onPaint(canvas, renderer);
}

bool IWidget::onCursorMove(const glm::vec2& pointPx, const CursorEvent& event, IInputContext& input) {
    if (not mVisible || not mEnabled) return false;
    for (auto& child : std::views::reverse(mChildren)) {
        if (child->onCursorMove(pointPx, event, input)) return true;
    }
    return false;
}

bool IWidget::onMouseButton(const glm::vec2& pointPx, const MouseButtonEvent& event, IInputContext& input) {
    if (not mVisible || not mEnabled) return false;
    for (auto& child : std::views::reverse(mChildren)) {
        if (child->onMouseButton(pointPx, event, input)) return true;
    }
    return false;
}

bool IWidget::onMouseScroll(const glm::vec2& pointPx, const MouseScrollEvent& event, IInputContext& input) {
    if (not mVisible || not mEnabled) return false;
    for (auto& child : std::views::reverse(mChildren)) {
        if (child->onMouseScroll(pointPx, event, input)) return true;
    }
    return false;
}

bool IWidget::onKeyboard(const KeyboardEvent& event) {
    return false;
}

bool IWidget::onChar(const CharEvent& event) {
    return false;
}

} // namespace Aello::GUI
