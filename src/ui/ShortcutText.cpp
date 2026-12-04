#include "ui/ShortcutText.hpp"

#include "config/Constants.hpp"
#include "core/Hotkeys.hpp"

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace copyclip::ui {

std::vector<QuickPick> quick_picks() {
    std::vector<QuickPick> picks;
    for (const std::pair<core::HotkeyPreset, core::HotkeySpec>& entry : core::all_presets()) {
        picks.push_back({.label = entry.second.display_name(),
                         .accelerator = core::accelerator_for(entry.first)});
    }
    return picks;
}

std::vector<QuickPick> paste_quick_picks() {
    // Defaults share config:: constants with Settings; extra picks are free-form.
    return {{.label = "Enter", .accelerator = std::string{config::kDefaultPasteAccelerator}},
            {.label = "Ctrl+Enter", .accelerator = std::string{config::kDefaultPinAccelerator}}};
}

std::vector<QuickPick> pin_quick_picks() {
    return {{.label = "Ctrl+Enter", .accelerator = std::string{config::kDefaultPinAccelerator}},
            {.label = "Ctrl+P", .accelerator = "<Control>p"}};
}

std::vector<std::string> parse_keybinding_paths(std::string_view list) {
    std::vector<std::string> paths;
    for (std::size_t open = list.find('\''); open != std::string_view::npos;) {
        const std::size_t close = list.find('\'', open + 1);
        if (close == std::string_view::npos) {
            break;
        }
        paths.emplace_back(list.substr(open + 1, close - open - 1));
        open = list.find('\'', close + 1);
    }
    return paths;
}

std::string build_keybinding_array(const std::vector<std::string>& paths) {
    if (paths.empty()) {
        return "@as []";
    }
    std::string result{"["};
    for (std::size_t i = 0; i < paths.size(); ++i) {
        if (i != 0) {
            result += ", ";
        }
        result += '\'';
        result += paths.at(i);
        result += '\'';
    }
    result += ']';
    return result;
}

std::vector<std::string> with_keybinding_entry(std::vector<std::string> entries,
                                               std::string_view entry,
                                               std::string_view reload_marker) {
    if (std::ranges::find(entries, entry) == entries.end()) {
        entries.emplace_back(entry);
    }
    if (!reload_marker.empty()) {
        if (const auto marker = std::ranges::find(entries, reload_marker);
            marker != entries.end()) {
            entries.erase(marker);
        } else {
            entries.emplace_back(reload_marker);
        }
    }
    return entries;
}

} // namespace copyclip::ui
