# Taskbar and Start customization

A transparent taskbar, a pure black Start menu, and a redesigned clock for Windows 11. Every setting lives inside the Start menu.

## Install

1. Download `Setup-x64.exe` (`Setup-arm64.exe` for ARM PCs).
2. Run it and choose **Install**. It needs no administrator rights and no runtime.
3. Open Start and select the sliders icon next to the power button.

The setup file always installs the newest version, so you only need to download it once.

The file is not code signed, so SmartScreen may warn you the first time. Choose **More info**, then **Run anyway**.

## Taskbar actions

Everything here is under **Actions** in the settings and off by default.

- Scroll over empty space, the tray, or app icons to change the volume, switch virtual desktops, or switch windows.
- Double-click or middle-click empty space to show the desktop, open Task Manager, mute, control media, take a screenshot, and more.
- Change the app icon size, or turn on a dock effect that enlarges icons near the pointer.
- Hide the hidden icons arrow or the notification bell.
- Switch Windows' own options: labels, End task, badges, flashing, seconds in the clock, and the show desktop corner.

## Arrange mode

Open **Layout**, **Arrange on the taskbar** and drag the clock, music widget or system monitor to the spot it should stick to: the left edge, either side of the app icons, or the tray icons. Drop one beside another to line them up. They move together with whatever they stick to. Double-click one to put it back, and press Esc when done. The same choices are in **Layout**, and **Exact position** moves Start, Search, Task view, Widgets, app icons and the tray.

## Desktop scenes

Open **Desktop** and pick a template to turn your desktop icons into a planet, Saturn, a solar system, a globe, a galaxy, an atom, a carousel or a helix. The scene moves while you can see the desktop and pauses 2 seconds after a full screen or maximized window covers it. Point at an icon and the scene waits, so you can open or right-click it right there. Dragging and renaming settle the icons first. Similar icons stay together, such as games, browsers, videos, photos and folders. Icons you drag stay where you put them. Turning it off restores the positions from before.

Items never cover each other. When apps are added, the clock and widgets automatically adjust, and they return to where you put them when there is room again.

## Music widget

Turn on **Actions**, **Show music widget** to see the current song on the taskbar with album art and playback buttons. Click it for a larger card with a seek bar. It works with any app that appears in the Windows media controls, such as Spotify or a browser. It can sit at the left edge, beside the tray, or beside the app icons.

## Updates

The app reads a small version file from this repository 30 seconds after it starts and once a day. When a newer version exists, a download icon appears next to the sliders icon in Start. Nothing downloads until you choose **Update**. You can turn the check off under **General**.

Each download must match the size and SHA-256 hash in the version file, otherwise it is rejected. Both files come from the `updates` branch over HTTPS, so anyone who can push to this repository can publish an update. Protect the GitHub account with two-factor authentication.

## Turn it off

| Method | What to do |
| --- | --- |
| Keyboard | Ctrl+Alt+Shift+U switches everything off, and on again |
| Start menu | Sliders icon, **General**, **Turn off customization** |
| Command | `"%LOCALAPPDATA%\Programs\TaskbarStart\TaskbarStart.exe" --off` (or `--on`) |
| Uninstall | Windows Settings, **Apps**, **Installed apps**, **Taskbar and Start menu** |

Turning it off restores the stock taskbar and Start menu and puts back every Windows setting that was changed. If Explorer, Start, or search crashes three times shortly after loading the module, it turns itself off.

## How it works

The Windows 11 taskbar and Start menu are XAML interfaces inside `explorer.exe`, `StartMenuExperienceHost.exe`, and `SearchHost.exe`. Windows has no public API for restyling them.

- `TaskbarStart.exe` loads a small module into those three processes with `InitializeXamlDiagnosticsEx`, the documented API behind Visual Studio's live visual tree.
- The module finds elements such as the taskbar background and changes their properties. It remembers each original value and restores it later. No system file is modified.
- `TaskbarStart.exe` then waits for events. It loads the module again when Explorer or Start restarts.

The element names are internal to Windows, and an update can rename them. The module ignores what it cannot find, so that part returns to its stock look instead of breaking.

Start normally plays its own opening slide. For the opening style you choose under **Motion** to replace it, the module tells the Start process, and only that process, that system animations are off. **Windows default** leaves the original slide in place.

While it is on, the app sets the Windows mode (the taskbar and Start menu theme, not the app theme) to match the Start background. You can change this under **Appearance**, **Light or dark mode**.

Do not run it together with Windhawk taskbar or Start mods, TranslucentTB, StartAllBack, or ExplorerPatcher. They change the same elements.

## Files

| Path | Content |
| --- | --- |
| `%LOCALAPPDATA%\Programs\TaskbarStart\TaskbarStart.exe` | App |
| `...\shell` | Module loaded into the shell |
| `...\data\settings.ini` | Settings, editable by hand; changes apply when saved |
| `...\native.ini` | Original Windows values, used to restore them |

`clock.dateformat` accepts any [Windows date picture](https://learn.microsoft.com/windows/win32/intl/day--month--year--and-era-format-pictures), for example `dddd, d MMMM yyyy`. Month names follow your Windows region.

The app connects only to `raw.githubusercontent.com`, to check for and download updates. It sends no personal data.

## Build

The build runs on Linux with [Zig](https://ziglang.org) 0.17 and the [C++/WinRT](https://github.com/microsoft/cppwinrt) headers:

```bash
ZIG=zig CPPWINRT=/path/to/cppwinrt/include ./build.sh
```

`.github/workflows/build.yml` runs on every code change to `main`. It builds both files, tests them on Windows 11 and Windows Server 2025 desktops, publishes them to the `updates` branch if every test passes, and then updates an old version from GitHub to prove it works.
