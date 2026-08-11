/**
 * @file NumberInput.hpp
 * @author Shodan
 * @brief A TextInput restricted to numeric values, plus increment/decrement buttons
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#pragma once

#include "Aello_GUI/Controls/Button.hpp"
#include "Aello_GUI/Controls/TextInput.hpp"
#include "Aello_GUI/Core/IWidget.hpp"

#include <Aello/Resource/IFontAsset.hpp>

#include <functional>
#include <limits>
#include <memory>

namespace Aello::GUI {

/// @brief A text field showing a numeric value, with +/- buttons stacked to its right
/// @details Composes an internal TextInput (typed/submitted text) with two internal
///          Button children ("+"/"-"), all added as ordinary children (see
///          IWidget::addChild()) - not a new rendering primitive of its own. Typing an
///          invalid value and pressing Enter (or clicking away) reverts the field to the
///          last valid value rather than accepting it - TextInput itself has no notion
///          of "numeric only" input filtering, so out-of-range/non-numeric text is only
///          ever caught at that point, not rejected keystroke-by-keystroke.
///
///          Like Button/Checkbox, this widget sizes itself from getMinSize() when placed
///          in an ISizer - but unlike them, its own rect must also be propagated to its
///          three children (see setRect()/onAttach()), since they're manually laid out
///          here rather than through another sizer.
class NumberInput : public IWidget {
private:
    static constexpr float kButtonColumnWidthPx = 20.0f;
    static constexpr float kColumnGapPx = 2.0f;

    TextInput* mTextInputPtr = nullptr;    ///< Non-owning - owned via IWidget::mChildren
    Button* mIncrementButtonPtr = nullptr; ///< Non-owning - owned via IWidget::mChildren
    Button* mDecrementButtonPtr = nullptr; ///< Non-owning - owned via IWidget::mChildren

    double mValue;
    double mStep;
    double mMin;
    double mMax;

    std::function<void(double)> mOnChange;

    /// @brief Clamp, apply to mValue, refresh the displayed text, and (if `notify`)
    ///        invoke mOnChange
    void setValueInternal(double value, bool notify);

    /// @brief Parse text typed into mTextInputPtr as a number and apply it, or revert
    ///        the display to the last valid value if it doesn't parse
    void applyTypedValue(const std::string& text);

    /// @brief Position the text field and +/- buttons within this widget's current rect
    void layoutChildren();

public:
    /// @brief Construct a number input
    /// @param font The font to render with - must outlive this number input
    /// @param initialValue The starting value
    /// @param step How much each +/- click changes the value by
    /// @param min The minimum allowed value (default: no lower bound)
    /// @param max The maximum allowed value (default: no upper bound)
    explicit NumberInput(std::shared_ptr<IFontAsset> font, double initialValue = 0.0, double step = 1.0,
                         double min = -std::numeric_limits<double>::infinity(),
                         double max = std::numeric_limits<double>::infinity());

    /// @brief Get the current value
    /// @return The current value
    double getValue() const {
        return mValue;
    }

    /// @brief Set the value programmatically (clamped to [min, max]), refreshing the
    ///        displayed text - does not invoke onChange, mirroring
    ///        Checkbox::setChecked()'s own "direct set doesn't fire the callback" convention
    /// @param value The new value
    void setValue(double value) {
        setValueInternal(value, false);
    }

    /// @brief Set the callback invoked when the value changes (+/- click, or a valid
    ///        typed value submitted)
    /// @param callback The callback to invoke, given the new value
    void setOnChange(std::function<void(double)> callback) {
        mOnChange = std::move(callback);
    }

    glm::vec2 getMinSize() const override;

    void setRect(const Rect& rect) override;
    void onAttach(Canvas& canvas, IRenderer& renderer) override;

    /// @brief Move this widget by re-laying out its children from the new rect, WITHOUT
    ///        also recursing into them generically - see IWidget::translate()'s own doc
    ///        comment on why a composite widget that lays its own children out from its
    ///        rect (rather than through addChild()+ISizer) must override this
    void translate(const glm::vec2& deltaPx) override {
        setRect(Rect{mRect.position + deltaPx, mRect.size});
    }
};

} // namespace Aello::GUI
