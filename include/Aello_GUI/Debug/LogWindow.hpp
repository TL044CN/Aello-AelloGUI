/**
 * @file LogWindow.hpp
 * @author Shodan
 * @brief F2 debug menu window showing Logger::recentEntries()
 * @version 0.1
 * @date 2026-08-23
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <Aello/Core/Logger.hpp>

#include <imgui.h>

#include <format>

namespace Aello::GUI {

/// @brief ImGui window listing Logger::recentEntries(), newest last, auto-
///        scrolling to the bottom as long as the user hasn't scrolled away
/// @ingroup cpp_api
class LogWindow {
private:
    bool mOpen = false;

public:
    /// @brief Show the window - called by DebugMenuLayer's own "Log" button
    void open() {
        mOpen = true;
    }

    /// @brief Draw the window if open - call once per frame from an
    ///        ImGui-drawing layer's onRender(), before ImGuiLayer's own (see
    ///        ImGuiLayer's doc comment on frame ordering)
    void draw() {
        if (not mOpen) return;

        ImGui::SetNextWindowSize(ImVec2(560.0f, 320.0f), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Log", &mOpen)) {
            ImGui::BeginChild("LogScroll", ImVec2(0.0f, 0.0f), false, ImGuiWindowFlags_HorizontalScrollbar);
            for (const LogEntry& entry : Logger::recentEntries()) {
                ImGui::TextUnformatted(
                    std::format("[{}] {}: {}", Logger::levelName(entry.level), entry.category, entry.message).c_str());
            }
            if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY()) ImGui::SetScrollHereY(1.0f);
            ImGui::EndChild();
        }
        ImGui::End();
    }
};

} // namespace Aello::GUI
