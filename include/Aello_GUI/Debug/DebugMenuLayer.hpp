/**
 * @file DebugMenuLayer.hpp
 * @author Shodan
 * @brief F2-toggled launcher for the debug inspector windows
 * @version 0.1
 * @date 2026-08-17
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include "Aello_GUI/Containers/Panel.hpp"
#include "Aello_GUI/Controls/Button.hpp"
#include "Aello_GUI/Controls/Label.hpp"
#include "Aello_GUI/Core/GUILayer.hpp"
#include "Aello_GUI/Layout/BoxSizer.hpp"

#include <Aello/Event/InputEvent_fwd.hpp>
#include <Aello/Event/KeyboardEvent.hpp>
#include <Aello/Renderer/ILayer.hpp>
#include <Aello/Renderer/IRenderer.hpp>
#include <Aello/Resource/IFontAsset.hpp>

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include <cstdint>
#include <memory>

namespace Aello::GUI {

/// @brief F2 opens/closes a small launcher panel with one button per debug
///        window; unlike a pause menu, does not freeze or swallow input for
///        the app underneath - only F2 itself is intercepted, everything
///        else forwards to the inner GUILayer, which only consumes input a
///        debug widget currently has focus for (see GUILayer::onKeyboard()'s
///        own doc comment)
/// @details Owns its own internal GUI::GUILayer by composition, same shape as
///          AelloArcade's PauseMenuLayer - every ILayer method below just
///          forwards to it, existing purely so this one class can also
///          intercept the raw F2 key.
class DebugMenuLayer : public ILayer {
private:
    std::unique_ptr<GUILayer> mGuiLayer;
    IWidget* mPanel = nullptr;

public:
    /// @param width The main window's width, in pixels
    /// @param height The main window's height, in pixels
    /// @param font Font for this menu's own widget labels - must outlive this layer
    /// @param logWindow Toggled by the "Log" button - must outlive this layer
    /// @param spriteWindow Toggled by the "Sprites" button - must outlive this layer
    /// @param materialWindow Toggled by the "Materials" button - must outlive this layer
    DebugMenuLayer(uint32_t width, uint32_t height, std::shared_ptr<IFontAsset> font, IWidget* logWindow,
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

    void onAttach(IRenderer& renderer) override {
        mGuiLayer->onAttach(renderer);
    }

    void onDetach() override {
        mGuiLayer->onDetach();
    }

    void onDestroy(IRenderer& renderer) override {
        mGuiLayer->onDestroy(renderer);
    }

    void onRender(IRenderer& renderer) override {
        mGuiLayer->onRender(renderer);
    }

    void onUpdate(float deltaTime, IRenderer& renderer) override {
        mGuiLayer->onUpdate(deltaTime, renderer);
    }

    bool onCursorMove(const CursorEvent& event) override {
        return mGuiLayer->onCursorMove(event);
    }

    bool onMouseButton(const MouseButtonEvent& event) override {
        return mGuiLayer->onMouseButton(event);
    }

    bool onMouseScroll(const MouseScrollEvent& event) override {
        return mGuiLayer->onMouseScroll(event);
    }

    bool onChar(const CharEvent& event) override {
        return mGuiLayer->onChar(event);
    }

    bool onWindowResize(const WindowResizeEvent& event) override {
        return mGuiLayer->onWindowResize(event);
    }

    /// @brief F2 toggles the launcher panel and always consumes; every other
    ///        key forwards to the inner GUILayer (see this class's own doc
    ///        comment on why that's not a blanket swallow like PauseMenuLayer's)
    bool onKeyboard(const KeyboardEvent& event) override {
        if (event.getKey() == GLFW_KEY_F2 && event.getAction() == GLFW_PRESS) {
            mPanel->setVisible(not mPanel->isVisible());
            return true;
        }
        return mGuiLayer->onKeyboard(event);
    }
};

} // namespace Aello::GUI
