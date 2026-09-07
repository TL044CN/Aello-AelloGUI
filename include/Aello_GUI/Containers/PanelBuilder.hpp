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

/// @brief Fluent builder for a Panel or Window with sizer-arranged children
/// @details The builder is short-lived. Callbacks must close over root() (stable),
///          never the builder or a wrapper object.
/// @ingroup cpp_api
class PanelBuilder {
    std::shared_ptr<IFontAsset> mFont;
    std::unique_ptr<Panel> mPanel; ///< Holds a Panel, or a Window when the titled ctor was used
    IWidget* mLastChild = nullptr;
    float mDefaultBorderPx = 0.0f;

public:
    /// @brief Create a builder for a bare Panel
    /// @param font The font used by labels and controls
    /// @param backgroundColor The panel's background color (RGBA)
    explicit PanelBuilder(std::shared_ptr<IFontAsset> font,
                          const glm::vec4& backgroundColor = glm::vec4(0.1f, 0.1f, 0.1f, 1.0f));

    /// @brief Create a builder for a titled, draggable Window
    /// @param font The font used by labels and controls
    /// @param title The window title
    /// @param backgroundColor The content background color (RGBA)
    PanelBuilder(std::shared_ptr<IFontAsset> font, std::string title,
                 const glm::vec4& backgroundColor = glm::vec4(0.12f, 0.12f, 0.16f, 0.95f));

    /// @brief Position/size the root (children are still laid out by the sizer)
    PanelBuilder& rect(const Rect& r);

    /// @brief Set the root to a vertical BoxSizer with the default border
    PanelBuilder& vertical(float defaultBorderPx = 0.0f);

    /// @brief Set the root to a horizontal BoxSizer with the default border
    PanelBuilder& horizontal(float defaultBorderPx = 0.0f);

    /// @brief Set the root to a GridSizer
    /// @param rows Grid row count
    /// @param cols Grid column count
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

    /// @brief Call a function on the last-added widget cast to type W
    template<typename W> PanelBuilder& tweak(const std::function<void(W&)>& fn) {
        if (mLastChild && fn) fn(static_cast<W&>(*mLastChild));
        return *this;
    }

    /// @brief Add a "Close" button that hides the root on click
    PanelBuilder& closeButton(std::string text = "Close");

    /// @brief Wire the title-bar close of a titled Window (no-op for a bare Panel)
    PanelBuilder& onClose(std::function<void()> fn);

    /// @brief Get the root widget (stable across build())
    IWidget* root() const {
        return mPanel.get();
    }

    /// @brief Release ownership of the assembled widget tree
    std::unique_ptr<IWidget> build();
};

} // namespace Aello::GUI
