/**
 * @file IInputContext.hpp
 * @author Shodan
 * @brief Interface a widget uses to request mouse capture, keyboard focus, or
 * z-order changes
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#pragma once

namespace Aello::GUI {

class IWidget;

/// @brief Interface passed down through every position-bearing input hook
///        (IWidget::onCursorMove/onMouseButton/onMouseScroll), letting a widget
///        reach back up to GUILayer without needing a pointer to it directly
/// @details GUILayer is the sole implementer - a widget never needs to know
///          that.
///
///          Mouse capture routes all cursor/button events to one widget
///          regardless of hit-testing, until released - used by a Window's
///          title-bar drag and a ScrollBar/Slider's thumb.
///
///          Keyboard focus routes KeyboardEvent/CharEvent to one widget - see
///          requestFocus(). GUILayer clears focus whenever a mouse press
///          lands outside the focused widget's bounds.
/// @ingroup cpp_api
class IInputContext {
public:
    /// @brief Virtual destructor for IInputContext
    virtual ~IInputContext() = default;

    /// @brief Route all subsequent cursor/mouse-button events directly to
    /// `widget`,
    ///        bypassing normal hit-test dispatch, until releaseMouse() is called
    /// @param widget The widget to capture input for
    virtual void captureMouse(IWidget* widget) = 0;

    /// @brief Release a previously captured widget, resuming normal hit-test
    /// dispatch
    virtual void releaseMouse() = 0;

    /// @brief Get the widget currently holding mouse capture
    /// @return The captured widget, or nullptr if none
    virtual IWidget* getCapturedWidget() const = 0;

    /// @brief Move a top-level widget (e.g. a clicked/dragged Window) to the
    /// front of
    ///        the paint/hit-test order - painted last (on top), hit-tested first
    /// @param rootWidget The top-level widget to raise - must be one of
    /// GUILayer's own
    ///                    direct root widgets (see GUILayer::addWidget()), not an
    ///                    arbitrary descendant
    virtual void bringToFront(IWidget* rootWidget) = 0;

    /// @brief Make `widget` the sole recipient of Aello::KeyboardEvent/CharEvent,
    /// until
    ///        something else takes focus or clearFocus() is called
    /// @details Calls the previously-focused widget's IWidget::onFocusLost() (if
    /// any)
    ///          and the new widget's IWidget::onFocusGained() - a no-op if
    ///          `widget` is already focused.
    /// @param widget The widget to focus
    virtual void requestFocus(IWidget* widget) = 0;

    /// @brief Clear keyboard focus, if any widget currently has it
    /// @details Calls the previously-focused widget's IWidget::onFocusLost() - a
    /// no-op
    ///          if nothing is currently focused.
    virtual void clearFocus() = 0;

    /// @brief Get the widget currently holding keyboard focus
    /// @return The focused widget, or nullptr if none
    virtual IWidget* getFocusedWidget() const = 0;
};

} // namespace Aello::GUI
