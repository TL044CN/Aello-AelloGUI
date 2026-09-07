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

/// @brief Arranges items in a single row or column
/// @details Proportion-0 items get their minimum size. Proportion>0 items share remaining space.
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
