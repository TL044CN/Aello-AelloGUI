/**
 * @file AssetPreviewWindow.hpp
 * @author Shodan
 * @brief Popup window hosting an AssetPreviewLayer's live viewport
 * @version 0.1
 * @date 2026-08-18
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include "Aello_GUI/Containers/Window.hpp"
#include "Aello_GUI/Controls/Button.hpp"
#include "Aello_GUI/Core/PopupWindow.hpp"
#include "Aello_GUI/Debug/AssetPreviewLayer.hpp"
#include "Aello_GUI/Debug/AssetPreviewViewportWidget.hpp"
#include "Aello_GUI/Layout/BoxSizer.hpp"

#include <Aello/Resource/IFontAsset.hpp>

#include <algorithm>
#include <cstdint>
#include <memory>

namespace Aello::GUI {

/// @brief One shared popup window wrapping an AssetPreviewViewportWidget plus a
///        Cube/Sphere toggle - reused for every click (matches MaterialDebugWindow's own
///        "one fixed-size window, reconfigured on demand" shape): opening a new preview
///        just calls the layer's previewX() method, then shows getRoot(), same idiom every
///        other PopupWindow-derived class in this codebase uses. Deliberately keeps no
///        state (and every callback below captures no `this`/wrapper reference) - only
///        getRoot()'s IWidget* and the AssetPreviewLayer& passed in are ever captured
///        long-term, since the AssetPreviewWindow object itself is typically a short-lived
///        stack variable in the caller's onInit() (see PopupWindow's own doc comment) -
///        capturing `this` in a callback that outlives it would dangle the moment onInit()
///        returns.
class AssetPreviewWindow : public PopupWindow {
public:
    /// @param width The main window's width, in pixels
    /// @param height The main window's height, in pixels
    /// @param font Font for this window's own widgets - must outlive this window
    /// @param layer The layer this window displays/drives - must outlive this window
    AssetPreviewWindow(uint32_t width, uint32_t height, std::shared_ptr<IFontAsset> font, AssetPreviewLayer& layer)
        : PopupWindow(width, height, font) {
        constexpr glm::vec2 kViewportSize{360.0f, 300.0f};
        constexpr float kButtonRowHeightPx = 40.0f;
        constexpr float kChromeAllowancePx = 44.0f; ///< Title bar + padding
        glm::vec2 windowSize(kViewportSize.x + 16.0f, kViewportSize.y + kButtonRowHeightPx + kChromeAllowancePx);
        glm::vec2 pos(std::max(0.0f, (static_cast<float>(width) - windowSize.x) * 0.5f),
                      std::max(0.0f, (static_cast<float>(height) - windowSize.y) * 0.5f));

        auto window = std::make_unique<Window>(mFont, "Preview");
        window->setRect(Rect{pos, windowSize});
        Window* windowPtr = window.get();
        window->setOnClose([windowPtr, &layer]() {
            windowPtr->setVisible(false);
            layer.setActive(false);
        });

        Rect content = window->getContentRect();
        window->addChild(std::make_unique<AssetPreviewViewportWidget>(kViewportSize, layer))
            ->setRect(Rect{content.position, kViewportSize});

        auto buttonRow = std::make_unique<Panel>();
        buttonRow->setSizer(std::make_unique<BoxSizer>(Orientation::Horizontal));
        buttonRow->setRect(Rect{glm::vec2(content.position.x, content.position.y + kViewportSize.y + 8.0f),
                                glm::vec2(kViewportSize.x, kButtonRowHeightPx)});

        auto cubeButton = std::make_unique<Button>(mFont, "Cube");
        cubeButton->setOnClick([&layer]() {
            layer.setPrimitive(AssetPreviewPrimitive::Cube);
        });
        buttonRow->addChild(std::move(cubeButton), 1.0f, 4.0f);

        auto sphereButton = std::make_unique<Button>(mFont, "Sphere");
        sphereButton->setOnClick([&layer]() {
            layer.setPrimitive(AssetPreviewPrimitive::Sphere);
        });
        buttonRow->addChild(std::move(sphereButton), 1.0f, 4.0f);

        window->addChild(std::move(buttonRow));

        setRoot(std::move(window));
        mRoot->setVisible(false);
    }
};

} // namespace Aello::GUI
