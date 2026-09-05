/**
 * @file SpriteDebugWindow.hpp
 * @author Shodan
 * @brief F2 debug menu window showing every live Aello::RSprite
 * @version 0.1
 * @date 2026-08-23
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <Aello/Renderer/Renderables/SpriteRenderable.hpp>

#include <imgui.h>

#include <format>

namespace Aello::GUI {

/// @brief ImGui window listing Aello::RSprite::liveSprites()
/// @ingroup cpp_api
class SpriteDebugWindow {
private:
    bool mOpen = false;

public:
    /// @brief Show the window - called by DebugMenuLayer's own "Sprites" button
    void open() {
        mOpen = true;
    }

    /// @brief Draw the window if open - call once per frame from an
    ///        ImGui-drawing layer's onRender(), before ImGuiLayer's own (see
    ///        ImGuiLayer's doc comment on frame ordering)
    void draw() {
        if (not mOpen) return;

        ImGui::SetNextWindowSize(ImVec2(560.0f, 320.0f), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Sprites", &mOpen)) {
            ImGui::BeginChild("SpriteScroll", ImVec2(0.0f, 0.0f), false, ImGuiWindowFlags_HorizontalScrollbar);
            for (const RSprite* sprite : RSprite::liveSprites()) {
                std::string atlasPath =
                    sprite->getAtlasAsset() ? sprite->getAtlasAsset()->getPath().string() : "(external texture)";
                ImGui::TextUnformatted(std::format("({:.1f}, {:.1f}) {:.1f}x{:.1f}  {}", sprite->getCenter().x,
                                                   sprite->getCenter().y, sprite->getSize().x, sprite->getSize().y,
                                                   atlasPath)
                                           .c_str());
            }
            ImGui::EndChild();
        }
        ImGui::End();
    }
};

} // namespace Aello::GUI
