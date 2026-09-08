/**
 * @file GUILayer.hpp
 * @author Shodan
 * @brief The one Aello::ILayer a consuming app pushes to host the Aello_GUI
 * widget tree
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#pragma once

#include "Aello_GUI/Core/Canvas.hpp"
#include "Aello_GUI/Core/IInputContext.hpp"
#include "Aello_GUI/Core/IWidget.hpp"

#include <Aello/Renderer/ILayer.hpp>
#include <Aello/Resource/IFontAsset.hpp>

#include <cstdint>
#include <memory>
#include <vector>

namespace Aello::GUI {

/// @brief The Aello::ILayer that hosts a widget tree.
/// @details Push this last so GUI input intercepts before scene layers. Input handlers return false when nothing is
/// hit. Implements IInputContext for mouse capture and keyboard focus.
/// @ingroup cpp_api
class GUILayer : public Aello::ILayer, public IInputContext {
private:
    Canvas mCanvas;
    uint32_t mWindowWidth;
    uint32_t mWindowHeight;

    bool mResizePending = false;

    std::shared_ptr<IFontAsset> mDefaultFont;

    std::vector<std::unique_ptr<IWidget>> mRoots;

    IWidget* mCapturedWidget = nullptr;

    IWidget* mFocusedWidget = nullptr;

    Aello::IRenderer* mRenderer = nullptr;

public:
    /// @brief Construct a GUI layer.
    /// @param windowWidth The main window's width, in pixels
    /// @param windowHeight The main window's height, in pixels
    /// @param defaultFont The font every widget renders text with; must outlive this layer
    GUILayer(uint32_t windowWidth, uint32_t windowHeight, std::shared_ptr<IFontAsset> defaultFont);

    /// @brief Add a top-level widget (a panel or window), taking ownership of it
    /// @param widget The widget to add
    /// @return Non-owning pointer to the added widget, for the caller to keep
    /// around
    IWidget* addWidget(std::unique_ptr<IWidget> widget);

    void onAttach(Aello::IRenderer& renderer) override;

    void onDetach() override;

    void onDestroy(Aello::IRenderer& renderer) override;

    void onRender(Aello::IRenderer& renderer) override;

    void onOffscreenPass(Aello::IRenderer& renderer) override;

    void onUpdate(float deltaTime, Aello::IRenderer& renderer) override;

    bool onCursorMove(const Aello::CursorEvent& event) override;

    bool onMouseButton(const Aello::MouseButtonEvent& event) override;

    bool onMouseScroll(const Aello::MouseScrollEvent& event) override;

    bool onKeyboard(const Aello::KeyboardEvent& event) override;

    bool onChar(const Aello::CharEvent& event) override;

    /// @brief Record a resize to apply at the start of the next onUpdate().
    /// @details Never returns true; all layers must hear resize events.
    bool onWindowResize(const Aello::WindowResizeEvent& event) override;

    /// @copydoc IInputContext::captureMouse
    void captureMouse(IWidget* widget) override;

    /// @copydoc IInputContext::releaseMouse
    void releaseMouse() override;

    /// @copydoc IInputContext::getCapturedWidget
    IWidget* getCapturedWidget() const override;

    /// @copydoc IInputContext::bringToFront
    void bringToFront(IWidget* rootWidget) override;

    /// @copydoc IInputContext::requestFocus
    void requestFocus(IWidget* widget) override;

    /// @copydoc IInputContext::clearFocus
    void clearFocus() override;

    /// @copydoc IInputContext::getFocusedWidget
    IWidget* getFocusedWidget() const override;
};

} // namespace Aello::GUI
