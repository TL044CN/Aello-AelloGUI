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

/// @brief A numeric text field with +/- buttons.
/// @details Composes a TextInput and two Button children. Invalid typed values revert to the last valid value.
/// @ingroup cpp_api
class NumberInput : public IWidget {
private:
    static constexpr float kButtonColumnWidthPx = 20.0f;
    static constexpr float kColumnGapPx = 2.0f;

    TextInput* mTextInputPtr = nullptr;
    Button* mIncrementButtonPtr = nullptr;
    Button* mDecrementButtonPtr = nullptr;

    double mValue;
    double mStep;
    double mMin;
    double mMax;

    std::function<void(double)> mOnChange;

    void setValueInternal(double value, bool notify);

    void applyTypedValue(const std::string& text);

    void layoutChildren();

public:
    /// @brief Construct a number input.
    /// @param font The font to render with; must outlive this number input
    /// @param initialValue The starting value
    /// @param step Value change per +/- click
    /// @param min The minimum allowed value
    /// @param max The maximum allowed value
    explicit NumberInput(std::shared_ptr<IFontAsset> font, double initialValue = 0.0, double step = 1.0,
                         double min = -std::numeric_limits<double>::infinity(),
                         double max = std::numeric_limits<double>::infinity());

    double getValue() const;

    /// @brief Set the value without invoking the change callback.
    void setValue(double value);

    /// @brief Set the callback for value changes.
    void setOnChange(std::function<void(double)> callback);

    glm::vec2 getMinSize() const override;

    void setRect(const Rect& rect) override;
    void onAttach(Canvas& canvas, IRenderer& renderer) override;

    void translate(const glm::vec2& deltaPx) override;
};

} // namespace Aello::GUI
