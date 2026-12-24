# Umbra

A transparent taskbar, a pure black Start menu, and a redesigned clock for Windows 11. Every setting lives inside the Start menu.

## Install

1. Download `Umbra-x64.exe` (`Umbra-arm64.exe` for ARM PCs).
2. Run it and choose **Install**. It needs no administrator rights and no runtime.
3. Open Start and select the sliders icon next to the power button.

The file is not code signed, so SmartScreen may warn you the first time. Choose **More info**, then **Run anyway**.

## Turn it off

| Method | What to do |
| --- | --- |
| Keyboard | Ctrl+Alt+Shift+U switches Umbra off, and on again |
| Start menu | Sliders icon, **General**, **Turn off Umbra** |
| Command | `"%LOCALAPPDATA%\Programs\Umbra\Umbra.exe" --off` (or `--on`) |
| Uninstall | Windows Settings, **Apps**, **Installed apps**, **Umbra** |

Turning it off restores the stock taskbar and Start menu and puts back every Windows setting Umbra changed. If Explorer, Start, or search crashes three times shortly after loading Umbra, it turns itself off.

## How it works

The Windows 11 taskbar and Start menu are XAML interfaces inside `explorer.exe`, `StartMenuExperienceHost.exe`, and `SearchHost.exe`. Windows has no public API for restyling them.

- `Umbra.exe` loads a small module into those three processes with `InitializeXamlDiagnosticsEx`, the documented API behind Visual Studio's live visual tree.
- The module finds elements such as the taskbar background and changes their properties. It remembers each original value and restores it later. No system file is modified.
- `Umbra.exe` then waits for events. It loads the module again when Explorer or Start restarts.

The element names are internal to Windows, and an update can rename them. Umbra ignores what it cannot find, so that part returns to its stock look instead of breaking.

While Umbra is on, it sets the Windows mode (the taskbar and Start menu theme, not the app theme) to match the Start background. You can change this under **Appearance**, **Light or dark mode**.

Do not run Umbra together with Windhawk taskbar or Start mods, TranslucentTB, StartAllBack, or ExplorerPatcher. They change the same elements.

## Files

| Path | Content |
| --- | --- |
| `%LOCALAPPDATA%\Programs\Umbra\Umbra.exe` | App |
| `...\shell` | Module loaded into the shell |
| `...\data\settings.ini` | Settings, editable by hand; changes apply when saved |
| `...\native.ini` | Original Windows values, used to restore them |

`clock.dateformat` accepts any [Windows date picture](https://learn.microsoft.com/windows/win32/intl/day--month--year--and-era-format-pictures), for example `dddd, d MMMM yyyy`. Month names follow your Windows region.

Umbra makes no network connections.

## Build

The build runs on Linux with [Zig](https://ziglang.org) 0.17 and the [C++/WinRT](https://github.com/microsoft/cppwinrt) headers:

```bash
ZIG=zig CPPWINRT=/path/to/cppwinrt/include ./build.sh
```

`.github/workflows/build.yml` shows the full setup. It builds both files and tests them on Windows 11 and Windows Server 2025 desktops.
