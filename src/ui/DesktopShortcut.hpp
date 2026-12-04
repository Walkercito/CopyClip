#pragma once

// Registers (or refreshes) a custom keybinding via gsettings so the running app
// is summoned by the given key combo — in GNOME's store, or Cinnamon's when
// XDG_CURRENT_DESKTOP names Cinnamon. The desktop owns the grab, so it works
// under Wayland too. Other custom shortcuts are preserved.

#include <string>

namespace copyclip::ui {

// Absolute path of the running executable — the command the desktop runs on the
// keypress. Empty if it cannot be resolved.
[[nodiscard]] std::string executable_path();

// Bind `accelerator` (a GTK accelerator, e.g. "<Super>v") to run `command`.
// Returns false (a no-op) when gsettings or the desktop's schema is unavailable.
bool register_desktop_shortcut(const std::string& command, const std::string& accelerator);

// Remove CopyClip's keybinding, leaving the user's other shortcuts intact.
bool unregister_desktop_shortcut();

// Whether CopyClip's keybinding is currently present in gsettings.
[[nodiscard]] bool is_desktop_shortcut_registered();

} // namespace copyclip::ui
