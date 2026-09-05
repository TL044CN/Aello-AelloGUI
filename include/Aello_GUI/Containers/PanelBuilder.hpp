/**
 * @file PanelBuilder.hpp
 * @author Shodan
 * @brief Fluent assembly of a Panel/Window widget subtree
 * @version 0.1
 * @date 2026-09-03
 *
 * @copyright Copyright (c) 2026
 *
 */

#pragma once

#include "Aello_GUI/Containers/Window.hpp"
#include "Aello_GUI/Core/IWidget.hpp"
#include "Aello_GUI/Core/Rect.hpp"

#include <Aello/Resource/IFontAsset.hpp>

#include <glm/glm.hpp>

#include <cstdint>
#include <functional>
#include <memory>
#include <string>

namespace Aello::GUI {

/// @brief Fluent builder for a Panel (or Window) plus its sizer-arranged
///        children, replacing the repetitive
///        `panel->setSizer(...); panel->addChild(std::make_unique<Label>(...), 0, 8); ...`
///        assembly.
/// @details Typical use in a GUI::PopupWindow subclass:
///          @code
///          auto panel = GUI::PanelBuilder(mFont)
///              .rect({pos, size})
///              .vertical(8.0f)                       // BoxSizer + default border for adds
///              .label("Settings")
///              .slider(v, 0.05, 0.0, 1.0, [&](double x){ ... })
///              .closeButton("Close")                 // hides root on click
///              .build();
///          setRoot(std::move(panel));
///          @endcode
///          The builder is a short-lived stack value. root() is the stable
///          `IWidget*` every wired callback closes over (equal to what setRoot()/
///          GUILayer::addWidget() later stores), so no callback ever captures the
///          builder or a PopupWindow wrapper - see the
///          aelloengine_popupwindow_dangling_capture note.
/// @ingroup cpp_api
class PanelBuilder {
    std::shared_ptr<IFontAsset> mFont;
    std::unique_ptr<Panel> mPanel; ///< Holds a Panel, or a Window when the titled ctor was used
    IWidget* mLastChild = nullptr;
    float mDefaultBorderPx = 0.0f;

public:
    /// @brief Build a bare Panel
    /// @param font Font used by label()/button()/checkbox()/textInput()/numberInput()
    /// @param backgroundColor The panel's solid background colour
    explicit PanelBuilder(std::shared_ptr<IFontAsset> font,
                          const glm::vec4& backgroundColor = glm::vec4(0.1f, 0.1f, 0.1f, 1.0f));

    /// @brief Build a titled, draggable Window instead of a bare Panel
    PanelBuilder(std::shared_ptr<IFontAsset> font, std::string title,
                 const glm::vec4& backgroundColor = glm::vec4(0.12f, 0.12f, 0.16f, 0.95f));

    /// @brief Position/size the root (children are still laid out by the sizer)
    PanelBuilder& rect(const Rect& r);

    /// @brief Give the root a vertical BoxSizer; subsequent add-shortcuts use
    ///        `defaultBorderPx` as their border unless overridden
    PanelBuilder& vertical(float defaultBorderPx = 0.0f);

    /// @brief Give the root a horizontal BoxSizer (see vertical())
    PanelBuilder& horizontal(float defaultBorderPx = 0.0f);

    /// @brief Give the root a GridSizer of `rows` x `cols`
    PanelBuilder& grid(uint32_t rows, uint32_t cols);

    PanelBuilder& label(std::string text, const glm::vec4& color = glm::vec4(1.0f));
    PanelBuilder& button(std::string text, std::function<void()> onClick = {});
    PanelBuilder& slider(double value, double step, double min, double max, std::function<void(double)> onChange = {});
    PanelBuilder& checkbox(std::string text, bool checked, std::function<void(bool)> onToggle = {});
    PanelBuilder& numberInput(double value, double step, double min, double max,
                              std::function<void(double)> onChange = {});
    PanelBuilder& textInput(std::string initial, std::function<void(const std::string&)> onSubmit = {});

    /// @brief Add an arbitrary widget at the current default border
    PanelBuilder& add(std::unique_ptr<IWidget> widget);

    /// @brief Add an arbitrary widget with an explicit sizer proportion/border
    PanelBuilder& add(std::unique_ptr<IWidget> widget, float proportion, float borderPx);

    /// @brief Run `fn` on the last-added widget cast to `W&` - for the rare
    ///        control that needs more than its one shortcut callback (e.g. a
    ///        TextInput wanting both setOnChange and setOnBlur)
    template<typename W> PanelBuilder& tweak(const std::function<void(W&)>& fn) {
        if (mLastChild && fn) fn(static_cast<W&>(*mLastChild));
        return *this;
    }

    /// @brief A "Close" button that hides the built root on click (the common
    ///        popup dismiss); prefer onClose() for a titled Window
    PanelBuilder& closeButton(std::string text = "Close");

    /// @brief Wire the title-bar close of a titled Window (no-op for a bare Panel)
    PanelBuilder& onClose(std::function<void()> fn);

    /// @brief The panel/window under construction - stable across build()
    IWidget* root() const {
        return mPanel.get();
    }

    /// @brief Hand ownership of the assembled subtree to the caller
    std::unique_ptr<IWidget> build();
};

} // namespace Aello::GUI
