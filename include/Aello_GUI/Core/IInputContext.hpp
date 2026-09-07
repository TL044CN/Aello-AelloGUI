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

/// @brief Interface for widgets to request mouse capture, keyboard focus, or z-order changes.
/// @ingroup cpp_api
class IInputContext {
public:
    virtual ~IInputContext() = default;

    /// @brief Route all subsequent cursor and mouse-button events to this widget, bypassing hit-testing.
    /// @param widget The widget to capture input for
    virtual void captureMouse(IWidget* widget) = 0;

    virtual void releaseMouse() = 0;

    virtual IWidget* getCapturedWidget() const = 0;

    /// @brief Move a top-level widget to the front (paint last, hit-test first).
    /// @param rootWidget The top-level widget to raise
    virtual void bringToFront(IWidget* rootWidget) = 0;

    /// @brief Route keyboard events to this widget until focus is lost.
    /// @param widget The widget to focus
    virtual void requestFocus(IWidget* widget) = 0;

    virtual void clearFocus() = 0;

    virtual IWidget* getFocusedWidget() const = 0;
};

} // namespace Aello::GUI
