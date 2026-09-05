/**
 * @file BoxSizer.hpp
 * @author Shodan
 * @brief A sizer arranging items in a single row or column
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#pragma once

#include "Aello_GUI/Layout/ISizer.hpp"

#include <vector>

namespace Aello::GUI {

/// @brief Which axis a BoxSizer lays its items out along
/// @ingroup cpp_api
enum class Orientation {
    Horizontal, ///< Items placed left to right
    Vertical    ///< Items placed top to bottom
};

/// @brief Arranges items in a single row (Orientation::Horizontal) or column
///        (Orientation::Vertical)
/// @details Every item's cross-axis size fills the available cross space (minus its own
///          border) - there are no per-item alignment flags in this first version, every
///          item stretches to fill. Along the main axis: a proportion-0 item gets exactly
///          its IWidget::getMinSize(); a proportion>0 item instead gets a share of
///          whatever main-axis space is left over after every proportion-0 item and every
///          item's border is reserved, weighted by its proportion relative to its
///          proportion>0 siblings.
/// @ingroup cpp_api
class BoxSizer : public ISizer {
private:
    struct Item {
        IWidget* widget;
        float proportion;
        float borderPx;
    };

    Orientation mOrientation;
    std::vector<Item> mItems;

public:
    /// @brief Construct a box sizer
    /// @param orientation Which axis to lay items out along
    explicit BoxSizer(Orientation orientation);

    void add(IWidget* widget, float proportion = 0.0f, float borderPx = 0.0f) override;
    void layout(const Rect& availableRect) override;

    /// @brief Sum of every proportion-0 item's own getMinSize() (main axis)
    ///        plus every item's border - proportion>0 items contribute only
    ///        their border, since they stretch to fill whatever's left over
    float computeMinMainSize() const override;
};

} // namespace Aello::GUI
