/**
 * @file SpriteDebugWindow.hpp
 * @author Shodan
 * @brief F2 debug menu window showing every live Aello::RSprite
 * @version 0.1
 * @date 2026-08-17
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include "Aello_GUI/Containers/Window.hpp"
#include "Aello_GUI/Core/PopupWindow.hpp"
#include "Aello_GUI/Debug/DebugListView.hpp"

#include <Aello/Renderer/Renderables/SpriteRenderable.hpp>
#include <Aello/Resource/IFontAsset.hpp>

#include <cstdint>
#include <format>
#include <memory>
#include <string>
#include <vector>

namespace Aello::GUI {

/// @brief Popup window listing Aello::RSprite::liveSprites()
class SpriteDebugWindow : public PopupWindow {
public:
    /// @param width The main window's width, in pixels
    /// @param height The main window's height, in pixels
    /// @param font Font for this window's own widgets - must outlive this window
    SpriteDebugWindow(uint32_t width, uint32_t height, std::shared_ptr<IFontAsset> font)
        : PopupWindow(width, height, font) {
        constexpr glm::vec2 kSize(560.0f, 320.0f);
        glm::vec2 pos((static_cast<float>(width) - kSize.x) * 0.5f, (static_cast<float>(height) - kSize.y) * 0.5f);

        auto window = std::make_unique<Window>(mFont, "Sprites");
        window->setRect(Rect{pos, kSize});
        Window* windowPtr = window.get();
        window->setOnClose([windowPtr]() {
            windowPtr->setVisible(false);
        });

        window->addChild(std::make_unique<DebugListView>(mFont, window->getContentRect(), [] {
            std::vector<std::string> rows;
            for (const RSprite* sprite : RSprite::liveSprites()) {
                std::string atlasPath =
                    sprite->getAtlasAsset() ? sprite->getAtlasAsset()->getPath().string() : "(external texture)";
                rows.push_back(std::format("({:.1f}, {:.1f}) {:.1f}x{:.1f}  {}", sprite->getCenter().x,
                                           sprite->getCenter().y, sprite->getSize().x, sprite->getSize().y, atlasPath));
            }
            return rows;
        }));

        setRoot(std::move(window));
        mRoot->setVisible(false);
    }
};

} // namespace Aello::GUI
