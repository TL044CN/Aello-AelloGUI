/**
 * @file PopupWindow.hpp
 * @author Shodan
 * @brief Base for a class that owns one whole GUILayer around a single root
 * widget
 * @version 0.1
 * @date 2026-08-13
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include "Aello_GUI/Core/GUILayer.hpp"
#include "Aello_GUI/Core/IWidget.hpp"

#include <Aello/Resource/IFontAsset.hpp>

#include <cstdint>
#include <memory>

namespace Aello::GUI {

/// @brief Owns one GUILayer around a single root widget (Window or Panel) and
///        releases it via releaseLayer()
/// @details Returns IWidget* from getRoot() (not the concrete root type). A subclass
///          that needs the concrete type can keep its own additional typed pointer.
/// @ingroup cpp_api
class PopupWindow {
protected:
    std::unique_ptr<GUILayer> mGuiLayer;

    std::shared_ptr<IFontAsset> mFont; ///< The font instance this popup's GUILayer uses

    IWidget* mRoot = nullptr;

    /// @brief Set this popup's root widget and record the non-owning pointer
    /// @param root The root widget, fully built
    /// @return The same pointer that getRoot() now returns
    IWidget* setRoot(std::unique_ptr<IWidget> root);

public:
    /// @brief Create a new PopupWindow with the given dimensions and font
    /// @param width The window width, in pixels
    /// @param height The window height, in pixels
    /// @param font The font this popup's GUILayer uses. Must outlive this popup.
    PopupWindow(uint32_t width, uint32_t height, std::shared_ptr<IFontAsset> font);

    virtual ~PopupWindow() = default;

    /// @brief Get this popup's root widget
    /// @return The root (non-owning, valid while this popup exists)
    IWidget* getRoot() const;

    /// @brief Release ownership of this popup's GUILayer
    /// @return The GUILayer, or null if already released
    std::unique_ptr<GUILayer> releaseLayer();
};

} // namespace Aello::GUI
