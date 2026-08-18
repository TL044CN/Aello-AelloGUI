/**
 * @file ClickablePanel.hpp
 * @author Shodan
 * @brief A Panel that also fires a callback when clicked
 * @version 0.1
 * @date 2026-08-18
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include "Aello_GUI/Containers/Panel.hpp"

#include <functional>

namespace Aello::GUI {

/// @brief A Panel that fires a callback on click - the same press-then-release-inside
///        contract as Button::onMouseButton(), just with no background/label logic of its
///        own (a plain Panel's normal background/children stay exactly as configured)
class ClickablePanel : public Panel {
private:
    bool mPressed = false;
    std::function<void()> mOnClick;

public:
    using Panel::Panel;

    /// @brief Set the callback invoked when this panel is clicked
    void setOnClick(std::function<void()> callback);

    /// @brief Dispatch to children first (see IWidget's own doc comment); if unconsumed,
    ///        track press/release-inside to fire the click callback
    bool onMouseButton(const glm::vec2& pointPx, const MouseButtonEvent& event, IInputContext& input) override;
};

} // namespace Aello::GUI
