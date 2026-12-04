#pragma once

// Pure helpers for desktop-shortcut registration — no GTK, so they unit-test
// headless. DesktopShortcut shells out to gsettings using these.

#include <string>
#include <string_view>
#include <vector>

namespace copyclip::ui {

// A built-in preset offered as a one-tap quick-pick in the shortcut UI.
struct QuickPick {
    std::string label;       // human label, e.g. "Super+V"
    std::string accelerator; // GNOME accelerator, e.g. "<Super>v"
};

// Built-in open-window presets as quick-picks (catalog order), for the global
// shortcut chooser.
[[nodiscard]] std::vector<QuickPick> quick_picks();

// Common in-window paste / pin combos offered next to free-form capture.
[[nodiscard]] std::vector<QuickPick> paste_quick_picks();
[[nodiscard]] std::vector<QuickPick> pin_quick_picks();

// Parse a gsettings string-array value ("[]", "@as []", or "['/a/', '/b/']")
// into its entries.
[[nodiscard]] std::vector<std::string> parse_keybinding_paths(std::string_view list);

// Render entries back into a gsettings string-array value ("@as []" when empty).
[[nodiscard]] std::string build_keybinding_array(const std::vector<std::string>& paths);

// `entries` with `entry` listed once. A non-empty `reload_marker` is toggled too,
// so the list always changes: Cinnamon reloads custom keybindings only then.
[[nodiscard]] std::vector<std::string> with_keybinding_entry(std::vector<std::string> entries,
                                                             std::string_view entry,
                                                             std::string_view reload_marker);

} // namespace copyclip::ui
