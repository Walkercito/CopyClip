<div align="center">

# CopyClip

Clipboard history for Linux.

CopyClip keeps the text, HTML and images you copy. Press <kbd>Super</kbd>+<kbd>V</kbd>, pick a clip,
and paste it into the window you left.

[![Release](https://img.shields.io/github/v/release/Walkercito/CopyClip?label=release)](https://github.com/Walkercito/CopyClip/releases)
[![License: MIT](https://img.shields.io/badge/license-MIT-yellow.svg)](LICENSE)

[Website](https://copyclip-eta.vercel.app) · [Docs](https://copyclip-eta.vercel.app/docs) · [Releases](https://github.com/Walkercito/CopyClip/releases)

<img src="assets/readme/hero.png" alt="A text editor with the CopyClip window open beside it, showing the clip just copied at the top of the history" width="100%"/>

</div>

## Install

```bash
curl -fsSL https://raw.githubusercontent.com/Walkercito/CopyClip/main/scripts/install.sh | bash
```

The script installs the `.deb` or `.rpm` for your distro, falls back to the AppImage, and builds
from source if neither fits. It also adds CopyClip to your login autostart, so it is already
running the next time you sign in. To install by hand, take a package for x86_64 or aarch64 from
the [releases page](https://github.com/Walkercito/CopyClip/releases).

The first time CopyClip starts, it asks which shortcut should open it and registers that shortcut
with GNOME or Cinnamon.

The install script sends one anonymous event (install, update or uninstall, and the version) so
installs can be counted. Your IP address is kept only as a salted hash that changes daily. To skip
it, run the script with `DO_NOT_TRACK=1`:

```bash
curl -fsSL https://raw.githubusercontent.com/Walkercito/CopyClip/main/scripts/install.sh | DO_NOT_TRACK=1 bash
```

The app itself makes no network requests.

To uninstall:

```bash
curl -fsSL https://raw.githubusercontent.com/Walkercito/CopyClip/main/scripts/install.sh | bash -s -- --uninstall
```

## What it does

<table>
<tr>
<td width="50%" valign="top">
<img src="assets/readme/search.png" alt="The search box with the word deploy typed and three matching clips" width="100%"/>
<p><b>Find a clip by typing.</b> The list narrows to the clips that match, with the matches
highlighted. <kbd>Enter</kbd> copies the one you picked.</p>
</td>
<td width="50%" valign="top">
<img src="assets/readme/pin.png" alt="Two pinned clips at the top of the history" width="100%"/>
<p><b>Pin the clips you reuse.</b> <kbd>Ctrl</kbd>+click pins a clip. Clearing the history and
the 70-clip limit both skip pinned clips.</p>
</td>
</tr>
<tr>
<td width="50%" valign="top">
<img src="assets/readme/images.png" alt="A copied image shown as a thumbnail with its size" width="100%"/>
<p><b>Keep images next to text.</b> A copied image shows as a thumbnail with its size. Pick it
and it goes back on the clipboard as an image.</p>
</td>
<td width="50%" valign="top">
<img src="assets/readme/settings.png" alt="The settings panel with its toggles" width="100%"/>
<p><b>Set it up in one dialog.</b> The gear at the top of the window opens the shortcut, the
theme, auto-paste and the panel icon.</p>
</td>
</tr>
</table>

## Paste back where you were

<img src="assets/readme/paste.jpg" alt="Super+V opens CopyClip, which pastes into Firefox, VS Code or Slack" width="100%"/>

When CopyClip hides, focus goes back to the window you came from. Turn on auto-paste in Settings
and CopyClip also presses <kbd>Ctrl</kbd>+<kbd>V</kbd> there for you:

- On an X11 session it sends the keystroke through XTEST. There is nothing to set up.
- On Wayland it uses a short-lived virtual keyboard on `/dev/uinput`, which reaches X11 and
  Wayland apps alike. Your user must be in the `input` group:

  ```bash
  sudo usermod -aG input $USER
  # log out and back in for the group to apply
  ```

- If neither works, it falls back to `xdotool`, `wtype` or `ydotool`, when one is installed.

Auto-paste is off by default. Without it, CopyClip puts the clip on the clipboard and you press
<kbd>Ctrl</kbd>+<kbd>V</kbd> yourself.

## Keys

| Key | Action |
|---|---|
| <kbd>Super</kbd>+<kbd>V</kbd> | Open or hide CopyClip (change it in Settings) |
| Type | Search the history |
| <kbd>↑</kbd> <kbd>↓</kbd> | Move the selection |
| <kbd>Enter</kbd> or click | Copy the selected clip, and paste it if auto-paste is on |
| <kbd>Ctrl</kbd>+<kbd>Enter</kbd> or <kbd>Ctrl</kbd>+click | Pin or unpin the selected clip |
| <kbd>Delete</kbd> | Remove the selected clip |
| <kbd>Esc</kbd> | Clear the search, or hide the window |

<kbd>Enter</kbd> and <kbd>Ctrl</kbd>+<kbd>Enter</kbd> can be rebound too.

## Settings and storage

CopyClip keeps everything in `~/.local/share/copyclip/` (or `$XDG_DATA_HOME/copyclip`):

- `history.db` holds the history, in a SQLite database in WAL mode. A clip copied twice keeps one
  entry, at the top.
- `settings.json` holds what the Settings dialog writes. These are the defaults:

```json
{
  "theme": "dark",
  "hotkey": "<Super>v",
  "paste_hotkey": "Return",
  "pin_hotkey": "<Control>Return",
  "max_history_items": 70,
  "auto_hide_on_copy": true,
  "auto_paste": false,
  "show_panel_icon": true
}
```

`theme` takes `dark`, `light` or `system`. Delete the folder and the history is gone.

## Desktops

CopyClip is developed and tested on GNOME, on X11 and Wayland. Cinnamon is supported since
v0.2.8. Other desktops may work; if yours does not, please
[open an issue](https://github.com/Walkercito/CopyClip/issues).

On Wayland, CopyClip reads the clipboard through XWayland. GNOME does not let a background app
read the Wayland clipboard directly, but it mirrors that clipboard to the X11 one, which any app
can watch without focus.

## Build from source

CopyClip is a native C++23 app with a GTK4 and libadwaita UI. It starts hidden when you log in
and waits for clipboard events instead of polling.

<details>
<summary>Prerequisites and build steps</summary>

You need CMake ≥ 3.28, Ninja, a C++23 compiler, and vcpkg with `VCPKG_ROOT` exported. GTK4,
libadwaita, gtkmm-4.0, Qt6 and libX11 come from your system, not vcpkg.

```bash
# Debian / Ubuntu
sudo apt install cmake ninja-build qt6-base-dev qt6-tools-dev libgl-dev \
             libx11-dev libxtst-dev libgtkmm-4.0-dev libadwaita-1-dev
```

vcpkg pulls the rest (GoogleTest, spdlog, nlohmann-json, SQLiteCpp) from the manifest at configure
time. Then:

```bash
git clone https://github.com/Walkercito/CopyClip.git
cd CopyClip
cmake --preset release
cmake --build --preset release
```

The presets are `debug`, `release` and `asan`. Pass `--background` to start the app hidden.

</details>

## Contributing

Read [CONTRIBUTING.md](CONTRIBUTING.md) before you open a pull request. It covers the setup, the
toolchain and the commit conventions. In short: `clang-format` and `clang-tidy` configs are
committed, warnings are errors, and a GoogleTest suite under ASan, UBSan and LSan gates merges.
Branch off `main` for feature work.

## Support

CopyClip is free and MIT-licensed. If it earns a spot in your workflow, a coffee or a star helps
keep it maintained.

<a href="https://buymeacoffee.com/walkercito"><img src="https://img.shields.io/badge/Buy_Me_a_Coffee-FFDD00?style=for-the-badge&logo=buymeacoffee&logoColor=black" alt="Buy Me a Coffee"></a>
<a href="https://ko-fi.com/walkercito"><img src="https://img.shields.io/badge/Ko--fi-FF5E5B?style=for-the-badge&logo=ko-fi&logoColor=white" alt="Ko-fi"></a>
<a href="https://www.paypal.me/KarlaMejiasArian"><img src="https://img.shields.io/badge/PayPal-0079C1?style=for-the-badge&logo=paypal&logoColor=white" alt="PayPal"></a>
<a href="https://walkercitodev.vercel.app/donate"><img src="https://img.shields.io/badge/Crypto-Donate-F7931A?style=for-the-badge&logo=bitcoin&logoColor=white" alt="Crypto donations"></a>

## License

MIT © 2024 Walkercito. See [LICENSE](LICENSE).
