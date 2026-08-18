/**
 * @file NumberInput.cpp
 * @author Shodan
 * @brief Implementation of NumberInput
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "Aello_GUI/Controls/NumberInput.hpp"

#include <algorithm>
#include <format>
#include <stdexcept>

namespace Aello::GUI {

namespace {
std::string formatValue(double value) {
    return std::format("{:g}", value);
}
} // namespace

NumberInput::NumberInput(std::shared_ptr<IFontAsset> font, double initialValue, double step, double min, double max)
    : mValue(std::clamp(initialValue, min, max)), mStep(step), mMin(min), mMax(max) {
    auto textInput = std::make_unique<TextInput>(font, formatValue(mValue));
    mTextInputPtr = textInput.get();
    mTextInputPtr->setOnSubmit([this](const std::string& text) {
        applyTypedValue(text);
    });
    mTextInputPtr->setOnBlur([this]() {
        applyTypedValue(mTextInputPtr->getText());
    });
    addChild(std::move(textInput));

    auto incrementButton = std::make_unique<Button>(font, "+");
    mIncrementButtonPtr = incrementButton.get();
    mIncrementButtonPtr->setOnClick([this]() {
        setValueInternal(mValue + mStep, true);
    });
    addChild(std::move(incrementButton));

    auto decrementButton = std::make_unique<Button>(font, "-");
    mDecrementButtonPtr = decrementButton.get();
    mDecrementButtonPtr->setOnClick([this]() {
        setValueInternal(mValue - mStep, true);
    });
    addChild(std::move(decrementButton));

    layoutChildren();
}

double NumberInput::getValue() const {
    return mValue;
}

void NumberInput::setValue(double value) {
    setValueInternal(value, false);
}

void NumberInput::setOnChange(std::function<void(double)> callback) {
    mOnChange = std::move(callback);
}

void NumberInput::translate(const glm::vec2& deltaPx) {
    setRect(Rect{mRect.position + deltaPx, mRect.size});
}

void NumberInput::setValueInternal(double value, bool notify) {
    mValue = std::clamp(value, mMin, mMax);
    mTextInputPtr->setText(formatValue(mValue));
    if (notify && mOnChange) mOnChange(mValue);
}

void NumberInput::applyTypedValue(const std::string& text) {
    try {
        std::size_t consumed = 0;
        double parsed = std::stod(text, &consumed);
        // Reject a merely-prefix-numeric string (e.g. "42abc") rather than silently
        // truncating it to the number std::stod happened to parse out of the front.
        if (consumed != text.size()) throw std::invalid_argument(text);
        setValueInternal(parsed, true);
    } catch (const std::exception&) {
        // Doesn't parse as a number - revert the display rather than accept it.
        mTextInputPtr->setText(formatValue(mValue));
    }
}

void NumberInput::layoutChildren() {
    Rect textRect;
    textRect.position = mRect.position;
    textRect.size = glm::vec2(mRect.size.x - kButtonColumnWidthPx - kColumnGapPx, mRect.size.y);
    mTextInputPtr->setRect(textRect);

    float buttonX = mRect.position.x + mRect.size.x - kButtonColumnWidthPx;
    float halfHeight = mRect.size.y * 0.5f;

    Rect incrementRect;
    incrementRect.position = glm::vec2(buttonX, mRect.position.y);
    incrementRect.size = glm::vec2(kButtonColumnWidthPx, halfHeight);
    mIncrementButtonPtr->setRect(incrementRect);

    Rect decrementRect;
    decrementRect.position = glm::vec2(buttonX, mRect.position.y + halfHeight);
    decrementRect.size = glm::vec2(kButtonColumnWidthPx, halfHeight);
    mDecrementButtonPtr->setRect(decrementRect);
}

glm::vec2 NumberInput::getMinSize() const {
    return glm::vec2(150.0f, 32.0f);
}

void NumberInput::setRect(const Rect& rect) {
    IWidget::setRect(rect);
    layoutChildren();
}

void NumberInput::onAttach(Canvas& canvas, IRenderer& renderer) {
    layoutChildren();
    IWidget::onAttach(canvas, renderer);
}

} // namespace Aello::GUI
