/**
 * @file PanelBuilder.cpp
 * @author Shodan
 * @brief Implementation of PanelBuilder
 * @version 0.1
 * @date 2026-09-03
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_GUI/Containers/PanelBuilder.hpp"

#include "Aello_GUI/Controls/Button.hpp"
#include "Aello_GUI/Controls/Checkbox.hpp"
#include "Aello_GUI/Controls/Label.hpp"
#include "Aello_GUI/Controls/NumberInput.hpp"
#include "Aello_GUI/Controls/Slider.hpp"
#include "Aello_GUI/Controls/TextInput.hpp"
#include "Aello_GUI/Layout/BoxSizer.hpp"
#include "Aello_GUI/Layout/GridSizer.hpp"

#include <utility>

namespace Aello::GUI {

PanelBuilder::PanelBuilder(std::shared_ptr<IFontAsset> font, const glm::vec4& backgroundColor)
    : mFont(std::move(font)), mPanel(std::make_unique<Panel>(backgroundColor)) {}

PanelBuilder::PanelBuilder(std::shared_ptr<IFontAsset> font, std::string title, const glm::vec4& backgroundColor)
    : mFont(std::move(font)), mPanel(std::make_unique<Window>(mFont, std::move(title), backgroundColor)) {}

PanelBuilder& PanelBuilder::rect(const Rect& r) {
    mPanel->setRect(r);
    return *this;
}

PanelBuilder& PanelBuilder::vertical(float defaultBorderPx) {
    mPanel->setSizer(std::make_unique<BoxSizer>(Orientation::Vertical));
    mDefaultBorderPx = defaultBorderPx;
    return *this;
}

PanelBuilder& PanelBuilder::horizontal(float defaultBorderPx) {
    mPanel->setSizer(std::make_unique<BoxSizer>(Orientation::Horizontal));
    mDefaultBorderPx = defaultBorderPx;
    return *this;
}

PanelBuilder& PanelBuilder::grid(uint32_t rows, uint32_t cols) {
    mPanel->setSizer(std::make_unique<GridSizer>(rows, cols));
    return *this;
}

PanelBuilder& PanelBuilder::add(std::unique_ptr<IWidget> widget) {
    return add(std::move(widget), 0.0f, mDefaultBorderPx);
}

PanelBuilder& PanelBuilder::add(std::unique_ptr<IWidget> widget, float proportion, float borderPx) {
    mLastChild = mPanel->addChild(std::move(widget), proportion, borderPx);
    return *this;
}

PanelBuilder& PanelBuilder::label(std::string text, const glm::vec4& color) {
    return add(std::make_unique<Label>(mFont, std::move(text), color));
}

PanelBuilder& PanelBuilder::button(std::string text, std::function<void()> onClick) {
    auto b = std::make_unique<Button>(mFont, std::move(text));
    if (onClick) b->setOnClick(std::move(onClick));
    return add(std::move(b));
}

PanelBuilder& PanelBuilder::slider(double value, double step, double min, double max,
                                   std::function<void(double)> onChange) {
    auto s = std::make_unique<Slider>(value, step, min, max);
    if (onChange) s->setOnChange(std::move(onChange));
    return add(std::move(s));
}

PanelBuilder& PanelBuilder::checkbox(std::string text, bool checked, std::function<void(bool)> onToggle) {
    auto c = std::make_unique<Checkbox>(mFont, std::move(text), checked);
    if (onToggle) c->setOnToggle(std::move(onToggle));
    return add(std::move(c));
}

PanelBuilder& PanelBuilder::numberInput(double value, double step, double min, double max,
                                        std::function<void(double)> onChange) {
    auto n = std::make_unique<NumberInput>(mFont, value, step, min, max);
    if (onChange) n->setOnChange(std::move(onChange));
    return add(std::move(n));
}

PanelBuilder& PanelBuilder::textInput(std::string initial, std::function<void(const std::string&)> onSubmit) {
    auto t = std::make_unique<TextInput>(mFont, std::move(initial));
    if (onSubmit) t->setOnSubmit(std::move(onSubmit));
    return add(std::move(t));
}

PanelBuilder& PanelBuilder::closeButton(std::string text) {
    IWidget* rootPtr = mPanel.get();
    return button(std::move(text), [rootPtr] {
        rootPtr->setVisible(false);
    });
}

PanelBuilder& PanelBuilder::onClose(std::function<void()> fn) {
    if (auto* window = dynamic_cast<Window*>(mPanel.get())) window->setOnClose(std::move(fn));
    return *this;
}

std::unique_ptr<IWidget> PanelBuilder::build() {
    return std::move(mPanel);
}

} // namespace Aello::GUI
