/**
 * @file ClickablePanel.cpp
 * @author Shodan
 * @brief Implementation of ClickablePanel
 * @version 0.1
 * @date 2026-08-18
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_GUI/Debug/ClickablePanel.hpp"

#include <GLFW/glfw3.h>

namespace Aello::GUI {

void ClickablePanel::setOnClick(std::function<void()> callback) {
    mOnClick = std::move(callback);
}

bool ClickablePanel::onMouseButton(const glm::vec2& pointPx, const MouseButtonEvent& event, IInputContext& input) {
    if (Panel::onMouseButton(pointPx, event, input)) return true;

    if (not isVisible() || not isEnabled()) return false;
    if (event.getButton() != GLFW_MOUSE_BUTTON_LEFT) return false;

    if (event.getAction() == GLFW_PRESS) {
        if (not hitTest(pointPx)) return false;
        mPressed = true;
        input.captureMouse(this);
        return true;
    }

    if (event.getAction() == GLFW_RELEASE) {
        if (not mPressed) return false;
        mPressed = false;
        input.releaseMouse();
        if (hitTest(pointPx) and mOnClick) mOnClick();
        return true;
    }

    return false;
}

} // namespace Aello::GUI
