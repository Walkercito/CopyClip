#include "ui/DesktopShortcut.hpp"

#include "ui/ShortcutText.hpp"

#include <glibmm/error.h>
#include <glibmm/miscutils.h>
#include <glibmm/spawn.h>

#include <spdlog/spdlog.h>

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <system_error>
#include <vector>

namespace copyclip::ui {

namespace {

// Where a GNOME-family desktop keeps custom keybindings: a string array of
// entries, and each entry's name/command/binding in a relocatable schema.
struct KeybindingStore {
    const char* list_schema;
    const char* list_key;
    const char* entry;          // CopyClip's item in the list
    const char* binding_schema; // the relocatable schema of the entry's keys
    const char* binding_path;   // where those keys live
    bool binding_is_list;       // Cinnamon binds a list of accelerators, GNOME one
    bool entry_is_shared;       // a numbered slot another shortcut may hold
    const char* reload_marker;  // toggled so the desktop reloads the list; "" for none
};

constexpr const char* kGnomeKeybindingPath =
    "/org/gnome/settings-daemon/plugins/media-keys/custom-keybindings/copyclip/";

constexpr KeybindingStore kGnomeStore{
    .list_schema = "org.gnome.settings-daemon.plugins.media-keys",
    .list_key = "custom-keybindings",
    .entry = kGnomeKeybindingPath,
    .binding_schema = "org.gnome.settings-daemon.plugins.media-keys.custom-keybinding",
    .binding_path = kGnomeKeybindingPath,
    .binding_is_list = false,
    .entry_is_shared = false,
    .reload_marker = "",
};

// cinnamon-settings parses every entry as "custom<N>", and Cinnamon's reload drops
// only bindings named "custom…". A high N stays clear of the ones it allocates.
// Cinnamon reloads only when the list changes, hence its "__dummy__" toggle.
constexpr KeybindingStore kCinnamonStore{
    .list_schema = "org.cinnamon.desktop.keybindings",
    .list_key = "custom-list",
    .entry = "custom900",
    .binding_schema = "org.cinnamon.desktop.keybindings.custom-keybinding",
    .binding_path = "/org/cinnamon/desktop/keybindings/custom-keybindings/custom900/",
    .binding_is_list = true,
    .entry_is_shared = true,
    .reload_marker = "__dummy__",
};

constexpr const char* kCurrentDesktopEnv = "XDG_CURRENT_DESKTOP";
constexpr const char* kCinnamonDesktop = "Cinnamon"; // Linux Mint sets "X-Cinnamon"
constexpr const char* kShortcutName = "CopyClip";

[[nodiscard]] const KeybindingStore& current_store() {
    const bool cinnamon =
        Glib::getenv(kCurrentDesktopEnv).find(kCinnamonDesktop) != std::string::npos;
    return cinnamon ? kCinnamonStore : kGnomeStore;
}

[[nodiscard]] bool gsettings_available() {
    return !Glib::find_program_in_path("gsettings").empty();
}

// Wrap a value as a GVariant string literal (CopyClip -> 'CopyClip'). Commands
// and accelerators never contain a single quote.
[[nodiscard]] std::string as_gvariant_string(const std::string& value) {
    return "'" + value + "'";
}

// Run `gsettings <args...>`, capturing stdout into `output` when given. Returns
// true only on a clean exit.
bool run_gsettings(const std::vector<std::string>& args, std::string* output) {
    std::vector<std::string> argv;
    argv.reserve(args.size() + 1);
    argv.emplace_back("gsettings");
    argv.insert(argv.end(), args.begin(), args.end());

    int wait_status = 0;
    try {
        Glib::spawn_sync("", argv, Glib::SpawnFlags::SEARCH_PATH, {}, output, nullptr,
                         &wait_status);
    } catch (const Glib::Error&) {
        return false;
    }
    return wait_status == 0;
}

[[nodiscard]] std::string trim_trailing_whitespace(std::string value) {
    while (!value.empty() &&
           (value.back() == '\n' || value.back() == '\r' || value.back() == ' ')) {
        value.pop_back();
    }
    return value;
}

// Empty when the list cannot be read: writing a list built from nothing would
// drop every other custom shortcut.
[[nodiscard]] std::optional<std::vector<std::string>>
custom_keybinding_entries(const KeybindingStore& store) {
    std::string current;
    if (!run_gsettings({"get", store.list_schema, store.list_key}, &current)) {
        return std::nullopt;
    }
    return parse_keybinding_paths(trim_trailing_whitespace(current));
}

[[nodiscard]] std::string binding_schema_path(const KeybindingStore& store) {
    return std::string{store.binding_schema} + ":" + store.binding_path;
}

enum class EntryOwner : std::uint8_t { Absent, CopyClip, Other };

// A shared slot is CopyClip's only while it carries CopyClip's name; another
// shortcut there must be neither overwritten nor removed.
[[nodiscard]] EntryOwner entry_owner(const KeybindingStore& store,
                                     const std::vector<std::string>& entries) {
    if (std::ranges::find(entries, store.entry) == entries.end()) {
        return EntryOwner::Absent;
    }
    if (!store.entry_is_shared) {
        return EntryOwner::CopyClip;
    }
    std::string name;
    const bool read = run_gsettings({"get", binding_schema_path(store), "name"}, &name);
    return read && trim_trailing_whitespace(name) == as_gvariant_string(kShortcutName)
               ? EntryOwner::CopyClip
               : EntryOwner::Other;
}

bool set_custom_keybinding_entries(const KeybindingStore& store,
                                   const std::vector<std::string>& entries) {
    return run_gsettings(
        {"set", store.list_schema, store.list_key, build_keybinding_array(entries)}, nullptr);
}

} // namespace

std::string executable_path() {
    std::error_code error;
    const std::filesystem::path exe = std::filesystem::read_symlink("/proc/self/exe", error);
    return error ? std::string{} : exe.string();
}

bool register_desktop_shortcut(const std::string& command, const std::string& accelerator) {
    if (command.empty() || accelerator.empty() || !gsettings_available()) {
        return false;
    }
    const KeybindingStore& store = current_store();
    const std::optional<std::vector<std::string>> entries = custom_keybinding_entries(store);
    if (!entries) {
        return false;
    }
    if (entry_owner(store, *entries) == EntryOwner::Other) {
        spdlog::warn("global shortcut: {} belongs to another shortcut; leaving it alone",
                     store.entry);
        return false;
    }
    const std::string binding_schema = binding_schema_path(store);
    const std::string binding = store.binding_is_list ? build_keybinding_array({accelerator})
                                                      : as_gvariant_string(accelerator);

    // Keys first, list last: a desktop that reloads on the list change must find
    // the new keys already written.
    const bool ok =
        run_gsettings({"set", binding_schema, "name", as_gvariant_string(kShortcutName)},
                      nullptr) &&
        run_gsettings({"set", binding_schema, "command", as_gvariant_string(command)}, nullptr) &&
        run_gsettings({"set", binding_schema, "binding", binding}, nullptr) &&
        set_custom_keybinding_entries(
            store, with_keybinding_entry(*entries, store.entry, store.reload_marker));
    if (!ok) {
        // A stale entry with partly-updated keys would read as "registered" while
        // binding the wrong thing — roll the whole thing back.
        spdlog::warn("global shortcut registration incomplete; rolling back");
        unregister_desktop_shortcut();
        return false;
    }
    return true;
}

bool unregister_desktop_shortcut() {
    if (!gsettings_available()) {
        return false;
    }
    const KeybindingStore& store = current_store();
    std::optional<std::vector<std::string>> entries = custom_keybinding_entries(store);
    if (!entries) {
        return false;
    }
    if (entry_owner(store, *entries) != EntryOwner::CopyClip) {
        return true; // CopyClip's binding is already absent
    }
    std::erase(*entries, store.entry);
    return set_custom_keybinding_entries(store, *entries);
}

bool is_desktop_shortcut_registered() {
    if (!gsettings_available()) {
        return false;
    }
    const KeybindingStore& store = current_store();
    const std::optional<std::vector<std::string>> entries = custom_keybinding_entries(store);
    return entries && entry_owner(store, *entries) == EntryOwner::CopyClip;
}

} // namespace copyclip::ui
