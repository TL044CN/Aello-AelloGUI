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
