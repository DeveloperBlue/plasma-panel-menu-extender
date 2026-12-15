# Plasma Panel Menu Extender

Add app shortcuts, such as **Open System Monitor**, to the KDE Plasma 6 panel right-click menu.

This is a small containment-action plugin that wraps Plasma's stock `org.kde.contextmenu` plugin and prepends entries from a JSON config. Plasma's own files are left untouched, and the stock panel entries are still provided by the original plugin.

## Features

- Add any number of app shortcuts to the panel context menu.
- Labels and icons are resolved automatically from installed desktop entries.
- Changes apply on the next right-click, with no plasmashell restart needed.
- Desktop right-click stays on the stock `org.kde.contextmenu`.
- Revert cleanly with `./uninstall.sh`.

## Requirements

- KDE Plasma 6 (tested on 6.7.5).
- CMake, a C++17 compiler, Qt 6, and KF6/Plasma development packages.
- The install scripts assume a systemd user session running `plasma-plasmashell.service`.

On Ubuntu/Debian:

```sh
sudo apt install cmake g++ extra-cmake-modules qt6-base-dev \
    libplasma-dev libkf6kio-dev libkf6service-dev libkf6i18n-dev \
    libkf6config-dev libkf6coreaddons-dev
```

On other distributions, install the equivalent Qt 6, KF6, and Plasma development packages.

## Installation

```sh
./install.sh
```

The script does not need sudo. It builds the plugin, installs it under `~/.local`, sets up `QT_PLUGIN_PATH` via `~/.config/environment.d/`, points the panel's `[ActionPlugins][1]` binding at `com.michaelrooplall.plasma-panel-menu-extender`, and restarts plasmashell.

The appletsrc is backed up once to `~/.config/plasma-org.kde.plasma.desktop-appletsrc.bak-panel-menu-extender`.

To build without installing:

```sh
cmake -Wno-dev -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
```

The compiled plugin is written to `build/plugin/com.michaelrooplall.plasma-panel-menu-extender.so`.

## Configuration

Optional JSON at `$XDG_CONFIG_HOME/plasma-panel-menu-extender.json` (usually `~/.config/plasma-panel-menu-extender.json`); override with `PLASMA_PANEL_MENU_EXTENDER_CONFIG`. Without the file, the built-in **Open System Monitor** action is shown. `"actions": []` leaves only the stock menu. Invalid files log a warning and fall back to the built-in action.

```sh
cp actions.example.json ~/.config/plasma-panel-menu-extender.json
```

```json
{
  "reloadOnOpen": true,
  "actions": [
    { "label": "Open System Monitor", "desktop": "org.kde.plasma-systemmonitor" },
    { "desktop": "org.kde.dolphin" },
    {
      "label": "Open Downloads",
      "icon": "folder-downloads",
      "exec": "dolphin",
      "args": ["--new-window", "~/Downloads"]
    }
  ]
}
```

| Key | Type | Description |
| --- | --- | --- |
| `reloadOnOpen` | boolean | Re-read on each right-click (default `true`); `false` reads only at plasmashell start/restart. |
| `actions` | array | Action objects; each needs at least one of `desktop` or `exec`. |
| `desktop` | string | Desktop file ID, e.g. `org.kde.kate` (`.desktop` suffix optional). Supplies default label/icon; launches via KService. |
| `exec` | string | Executable name or path, not a shell command; use `args`. If `desktop` is also set, `exec` launches while `desktop` supplies default label/icon. |
| `args` | string array | Arguments for `exec`; ignored for desktop-only launches. |
| `label` | string | Menu text override. |
| `icon` | string | Icon theme name or absolute image path. |

Leading `~/` is expanded in `exec` and `args`; no other shell expansion is used. Unknown keys are ignored; invalid entries are skipped with a journal warning.

Omitted labels and icons come from the app's desktop entry (for `exec`, matched by executable basename). If none is found, the label becomes the desktop ID or executable basename, and the icon falls back to a theme icon named after the executable, then `application-x-executable`.

## Uninstallation

```sh
./uninstall.sh
```

This restores the stock panel binding, removes the plugin `.so` and the `environment.d` drop-in, and restarts plasmashell. The appletsrc backup is left in place.

## Troubleshooting

Warnings and launch failures are logged with the prefix `com.michaelrooplall.plasma-panel-menu-extender:`:

```sh
journalctl --user -u plasma-plasmashell.service -n 30 --no-pager
```

If a Plasma update breaks the plugin and panel right-click stops working, run `./uninstall.sh` to restore the stock menu.

The config is user-owned and shortcuts run with your user privileges. Don't install a config file from an untrusted source.
