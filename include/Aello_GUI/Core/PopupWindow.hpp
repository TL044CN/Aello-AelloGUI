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

/// @brief Owns one whole GUILayer around exactly one root widget (a Window or a
///        Panel), handing the layer off via releaseLayer() to the caller's
///        Aello::Application::mLayers - the ownership-transfer idiom every
///        standalone popup-window class in a consuming app was independently
///        reimplementing (own a GUILayer, build one root widget, keep a
///        non-owning pointer to it, expose releaseLayer()).
/// @details Returns IWidget* from getRoot() rather than the concrete root type
/// -
///          no call site anywhere needs Window-/Panel-specific methods on the
///          returned pointer (every consumer only ever calls
///          IWidget::setVisible() on it), so there is nothing to gain from
///          templating this on the root type. A subclass that DOES need the
///          concrete type back (e.g. to call a Window-only method) can simply
///          keep its own additional typed pointer alongside the inherited one.
class PopupWindow {
protected:
    std::unique_ptr<GUILayer> mGuiLayer;

    /// @brief The same font instance passed to the constructor, kept around so a
    ///        subclass that builds its font from scratch (rather than receiving
    ///        an already-loaded one from its caller) can reuse the exact instance
    ///        its GUILayer is bound to, instead of loading a second redundant
    ///        copy
    std::shared_ptr<IFontAsset> mFont;

    IWidget* mRoot = nullptr;

    /// @brief Hand a fully-built root widget (a Window or Panel) to the GUILayer
    ///        and record the returned non-owning pointer as getRoot()
    /// @param root The root widget, fully built
    /// @return The same pointer getRoot() now returns
    IWidget* setRoot(std::unique_ptr<IWidget> root) {
        mRoot = mGuiLayer->addWidget(std::move(root));
        return mRoot;
    }

public:
    /// @param width The main window's width, in pixels
    /// @param height The main window's height, in pixels
    /// @param font The font this popup's own GUILayer renders every widget with -
    ///              must outlive this popup window (see Canvas::init()'s own doc
    ///              comment on why a GUILayer is bound to a single font)
    PopupWindow(uint32_t width, uint32_t height, std::shared_ptr<IFontAsset> font)
        : mGuiLayer(std::make_unique<GUILayer>(width, height, font)), mFont(std::move(font)) {}

    virtual ~PopupWindow() = default;

    /// @brief Get this popup's one root widget, e.g. to show/hide it
    /// @return The root - non-owning, valid for as long as its GUILayer is
    IWidget* getRoot() const {
        return mRoot;
    }

    /// @brief Release ownership of this popup's GUILayer, for the caller to push
    ///        into Aello::Application::mLayers
    /// @return The GUILayer - null if already released
    std::unique_ptr<GUILayer> releaseLayer() {
        return std::move(mGuiLayer);
    }
};

} // namespace Aello::GUI
