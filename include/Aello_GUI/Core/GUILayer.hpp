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

/// @brief The single Aello::ILayer a consuming app instantiates and pushes into
/// its own
///        Aello::Application::mLayers to host an Aello_GUI widget tree
/// @details Push this LAST (Aello::Application::onEvent dispatches to layers in
/// reverse
///          push order, so the last-pushed layer gets first refusal on input)
///          so GUI panels/windows intercept input meant for them before it
///          reaches any 3D-scene layer underneath. Every input hook returns
///          false whenever nothing in the tree was hit, so clicks/drags outside
///          any GUI panel still fall through to whatever's beneath (e.g. an
///          orbit camera controller) - this is the one integration contract the
///          rest of a consuming app needs to know about.
///
///          Aello::MouseButtonEvent/Aello::MouseScrollEvent carry no cursor
///          position of their own, so this layer caches the last
///          Aello::CursorEvent position in ILayer's own protected
///          mLastCursorX/mLastCursorY/mHasLastCursorPos (the same fields
///          ILayer's default camera-controller forwarding already uses) and
///          passes it down explicitly to the widget tree.
///
///          Also implements IInputContext, so a widget (e.g. Window's title-bar
///          drag, Button's press/release-outside-cancels) can request mouse
///          capture, and a widget like TextInput can request keyboard focus,
///          without needing a pointer back to this layer specifically.
///          Aello::KeyboardEvent/Aello::CharEvent are routed directly to
///          whichever widget currently holds focus (see
///          IInputContext::requestFocus()), not through tree dispatch - and a
///          mouse press landing outside the focused widget's bounds clears
///          focus before normal dispatch proceeds, so "click elsewhere to stop
///          typing" works for free.
class GUILayer : public Aello::ILayer, public IInputContext {
private:
    Canvas mCanvas;
    uint32_t mWindowWidth;
    uint32_t mWindowHeight;

    /// @brief Set by onWindowResize(), consumed (and cleared) at the top of the next
    ///        onUpdate()
    /// @details A live border-drag can fire many resize events per second - rebuilding
    ///          every widget's GPU geometry synchronously inside each one would churn
    ///          GPU resources far faster than the frame loop can keep up with,
    ///          appearing to hang for the whole drag. Deferring to once per rendered
    ///          frame mirrors VulkanRenderer's own mFramebufferResized coalescing.
    bool mResizePending = false;

    /// @brief The font every widget in this layer's tree renders text with - see
    ///        Canvas::init()'s own doc comment on why this is a single,
    ///        layer-wide font
    std::shared_ptr<IFontAsset> mDefaultFont;

    /// @brief Top-level widgets (panels/windows), painted back-to-front and
    /// hit-tested
    ///        front-to-back (last-added first)
    std::vector<std::unique_ptr<IWidget>> mRoots;

    /// @brief The widget currently holding mouse capture (see IInputContext), or
    ///        nullptr - non-owning, always one of mRoots or a descendant of one
    IWidget* mCapturedWidget = nullptr;

    /// @brief The widget currently holding keyboard focus (see IInputContext), or
    ///        nullptr - non-owning, always one of mRoots or a descendant of one
    IWidget* mFocusedWidget = nullptr;

    /// @brief Captured from onAttach()'s parameter - onDetach() has no IRenderer&
    /// of its
    ///        own (see Aello::ILayer::onDetach()'s signature), but destroying
    ///        each widget's GPU resources needs one, same reasoning
    ///        Aello::AudioDemoLayer captures its own mRenderer for setText() from
    ///        onKeyboard()
    Aello::IRenderer* mRenderer = nullptr;

public:
    /// @brief Construct a GUI layer
    /// @param windowWidth The main window's width, in pixels - used for
    /// pixel<->NDC
    ///                     conversion (see Canvas)
    /// @param windowHeight The main window's height, in pixels
    /// @param defaultFont The font every widget in this layer's tree renders text
    /// with -
    ///                     must outlive this layer (see Canvas::init()'s own doc
    ///                     comment on why this is layer-wide rather than
    ///                     per-widget)
    GUILayer(uint32_t windowWidth, uint32_t windowHeight, std::shared_ptr<IFontAsset> defaultFont);

    /// @brief Add a top-level widget (a panel or window), taking ownership of it
    /// @param widget The widget to add
    /// @return Non-owning pointer to the added widget, for the caller to keep
    /// around
    IWidget* addWidget(std::unique_ptr<IWidget> widget);

    /// @brief Initialize this layer's Canvas and every widget's GPU resources
    void onAttach(Aello::IRenderer& renderer) override;

    /// @brief Destroy every widget's GPU resources
    void onDetach() override;

    /// @brief Overrides Aello::ILayer's default (which only walks mRenderables,
    ///        empty here) - forwards to the existing
    ///        onDetach()/IWidget::onDetach() cascade, which already correctly
    ///        releases every widget's GPU resources but, being
    ///        ILayer::onDetach()'s own override, was never actually called by
    ///        anything (see ILayer::onDestroy()'s doc comment)
    void onDestroy(Aello::IRenderer& /*renderer*/) override {
        onDetach();
    }

    /// @brief Paint every top-level widget, back-to-front
    void onRender(Aello::IRenderer& renderer) override;

    /// @brief Perform any offscreen appearance-capture passes requested this
    /// frame
    /// @details Walks the whole widget tree via IWidget::forEachCaptureRequest()
    /// - see
    ///          IWidget::needsFreezeCapture()'s own doc comment for why this has
    ///          to happen here (the one point in the frame an offscreen pass can
    ///          be recorded) rather than synchronously from whatever input event
    ///          first requested the capture.
    void onShadowPass(Aello::IRenderer& renderer) override;

    /// @brief Apply any pending resize (see mResizePending), then update every widget
    ///        (e.g. caret blink timers)
    void onUpdate(float deltaTime, Aello::IRenderer& renderer) override;

    /// @brief Cache the cursor position and dispatch to the widget tree (or the
    ///        captured widget, if any - see IInputContext::captureMouse())
    bool onCursorMove(const Aello::CursorEvent& event) override;

    /// @brief Dispatch to the widget tree (or the captured widget) at the
    /// last-cached
    ///        cursor position
    bool onMouseButton(const Aello::MouseButtonEvent& event) override;

    /// @brief Dispatch to the widget tree (or the captured widget) at the
    /// last-cached
    ///        cursor position
    bool onMouseScroll(const Aello::MouseScrollEvent& event) override;

    /// @brief Route to the focused widget, if any and still visible; otherwise a
    /// no-op
    bool onKeyboard(const Aello::KeyboardEvent& event) override;

    /// @brief Route to the focused widget, if any and still visible; otherwise a
    /// no-op
    bool onChar(const Aello::CharEvent& event) override;

    /// @brief Record a pending resize, applied at the top of the next onUpdate()
    /// @details Deliberately cheap - see mResizePending's own doc comment on why the
    ///          actual Canvas/widget rebuild is deferred rather than done here. Never
    ///          consumes (always returns false) - unlike the input hooks above, a
    ///          resize is a broadcast every GUILayer (and whatever's beneath them,
    ///          e.g. a camera-aspect-updating scene layer) needs to see, not a
    ///          first-consumer-wins event; see Aello::Application::onEvent's dispatch
    ///          for why returning true here would silently stop other layers from
    ///          hearing about the same resize.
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
