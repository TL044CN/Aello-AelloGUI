/**
 * @file ISizer.hpp
 * @author Shodan
 * @brief Base interface for layout algorithms that position a container's children
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#pragma once

#include "Aello_GUI/Core/Rect.hpp"

namespace Aello::GUI {

class IWidget;

/// @brief Layout math for arranging a container's children within a Rect
/// @details A sizer only calls IWidget::setRect() on registered widgets. Widgets must be
///          added separately as container children (Panel::addChild()).
/// @ingroup cpp_api
class ISizer {
public:
    virtual ~ISizer() = default;

    /// @brief Register a widget for layout
    /// @param widget The widget to lay out
    /// @param proportion Share of leftover space (0 = minimum size, no stretch)
    /// @param borderPx Padding around this item, in pixels
    virtual void add(IWidget* widget, float proportion = 0.0f, float borderPx = 0.0f) = 0;

    /// @brief Compute and apply every item's Rect within the available space
    /// @param availableRect The space to lay out within
    virtual void layout(const Rect& availableRect) = 0;

    /// @brief Get the minimum main-axis size required by current items
    /// @return The minimum required main-axis size, in pixels
    virtual float computeMinMainSize() const;
};

} // namespace Aello::GUI
