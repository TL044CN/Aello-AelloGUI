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

/// @brief Pure layout math for arranging a container's children within a Rect
/// @details A sizer never owns or paints anything - it only calls IWidget::setRect() on
///          the widgets registered with it. A widget must still separately be added as
///          an actual child of its container (see Panel::addChild()) for
///          painting/hit-testing/attach dispatch to reach it; add() here only registers
///          it for layout math. See Panel::setSizer() for how the two get wired
///          together, and Panel::onAttach() for when layout() actually runs (once,
///          before children build their GPU resources - re-running layout() after a
///          container has already attached is not yet supported, see Panel::setRect()'s
///          own doc comment).
class ISizer {
public:
    /// @brief Virtual destructor for ISizer
    virtual ~ISizer() = default;

    /// @brief Register a widget for this sizer to lay out
    /// @param widget The widget to lay out - must also be added as a child of the
    ///               container this sizer belongs to (see Panel::addChild()); this only
    ///               registers it for layout math, it does not take ownership
    /// @param proportion How much of the sizer's leftover space (after every item's
    ///                   minimum size is reserved) this item should stretch to fill,
    ///                   relative to its siblings' proportions - 0 (the default) means
    ///                   "exactly its minimum size, no stretch". Ignored by GridSizer,
    ///                   whose cells are always uniform size.
    /// @param borderPx Padding around this item, in pixels
    virtual void add(IWidget* widget, float proportion = 0.0f, float borderPx = 0.0f) = 0;

    /// @brief Compute and apply every registered item's Rect within the given space
    /// @param availableRect The space to lay out within
    virtual void layout(const Rect& availableRect) = 0;

    /// @brief The minimum main-axis size this sizer's current items need, so
    ///        a container can size itself to fit before layout() ever runs
    ///        instead of guessing a fixed size and letting content overflow it
    /// @details Default: 0 (no minimum) - correct for a sizer like GridSizer,
    ///          which always divides whatever space it's given rather than
    ///          accumulating a required size from its items.
    /// @return The minimum required main-axis size, in pixels
    virtual float computeMinMainSize() const {
        return 0.0f;
    }
};

} // namespace Aello::GUI
