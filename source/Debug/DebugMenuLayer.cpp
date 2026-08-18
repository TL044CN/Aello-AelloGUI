/**
 * @file DebugMenuLayer.cpp
 * @author Shodan
 * @brief F2-toggled launcher for the debug inspector windows
 * @version 0.1
 * @date 2026-08-18
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "Aello_GUI/Debug/DebugMenuLayer.hpp"

#include "Aello_GUI/Containers/Panel.hpp"
#include "Aello_GUI/Controls/Button.hpp"
#include "Aello_GUI/Controls/Label.hpp"
#include "Aello_GUI/Layout/BoxSizer.hpp"

#include <Aello/Event/CharEvent.hpp>
#include <Aello/Event/CursorEvent.hpp>
#include <Aello/Event/KeyboardEvent.hpp>
#include <Aello/Event/MouseButtonEvent.hpp>
#include <Aello/Event/MouseScrollEvent.hpp>
#include <Aello/Event/WindowResizeEvent.hpp>

#include <GLFW/glfw3.h>

namespace Aello::GUI {

DebugMenuLayer::DebugMenuLayer(uint32_t width, uint32_t height, std::shared_ptr<IFontAsset> font, IWidget* logWindow,
                               IWidget* spriteWindow, IWidget* materialWindow) {
    mGuiLayer = std::make_unique<GUILayer>(width, height, font);

    constexpr float kPanelWidth = 160.0f;
    auto panel = std::make_unique<Panel>();
    panel->setSizer(std::make_unique<BoxSizer>(Orientation::Vertical));

    panel->addChild(std::make_unique<Label>(font, "Debug Menu"), 0.0f, 8.0f);

    auto addButton = [&](const char* label, IWidget* target) {
        auto button = std::make_unique<Button>(font, label);
        button->setOnClick([target]() {
            target->setVisible(true);
        });
        panel->addChild(std::move(button), 0.0f, 8.0f);
    };
    addButton("Log", logWindow);
    addButton("Sprites", spriteWindow);
    addButton("Materials", materialWindow);

    // Sized to fit its children exactly (see BoxSizer::computeMinMainSize())
    // rather than a guessed fixed height, so an added/taller item can never
    // overflow the panel's own background.
    float panelHeight = panel->getSizer()->computeMinMainSize();
    panel->setRect(Rect{glm::vec2(20.0f, 20.0f), glm::vec2(kPanelWidth, panelHeight)});

    mPanel = mGuiLayer->addWidget(std::move(panel));
    mPanel->setVisible(false);
}

void DebugMenuLayer::onAttach(IRenderer& renderer) {
    mGuiLayer->onAttach(renderer);
}

void DebugMenuLayer::onDetach() {
    mGuiLayer->onDetach();
}

void DebugMenuLayer::onDestroy(IRenderer& renderer) {
    mGuiLayer->onDestroy(renderer);
}

void DebugMenuLayer::onRender(IRenderer& renderer) {
    mGuiLayer->onRender(renderer);
}

void DebugMenuLayer::onUpdate(float deltaTime, IRenderer& renderer) {
    mGuiLayer->onUpdate(deltaTime, renderer);
}

bool DebugMenuLayer::onCursorMove(const CursorEvent& event) {
    return mGuiLayer->onCursorMove(event);
}

bool DebugMenuLayer::onMouseButton(const MouseButtonEvent& event) {
    return mGuiLayer->onMouseButton(event);
}

bool DebugMenuLayer::onMouseScroll(const MouseScrollEvent& event) {
    return mGuiLayer->onMouseScroll(event);
}

bool DebugMenuLayer::onChar(const CharEvent& event) {
    return mGuiLayer->onChar(event);
}

bool DebugMenuLayer::onWindowResize(const WindowResizeEvent& event) {
    return mGuiLayer->onWindowResize(event);
}

bool DebugMenuLayer::onKeyboard(const KeyboardEvent& event) {
    if (event.getKey() == GLFW_KEY_F2 && event.getAction() == GLFW_PRESS) {
        mPanel->setVisible(not mPanel->isVisible());
        return true;
    }
    return mGuiLayer->onKeyboard(event);
}

} // namespace Aello::GUI
