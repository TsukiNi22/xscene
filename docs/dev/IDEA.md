# xscene: idea

Status: idea validated on 2026-12-23, no code. `(assumed)` = decided by the writer, not yet confirmed.

## Goal
Save a working setup as a scene and bring it back in one action: terminals, apps, windows, macros. Switch between
scenes and clean the desktop.

## Users
Someone alternating between several contexts (work, project, gaming, study) on one or two machines.

## What exists

| Tool | Strength | Missing |
| ---- | -------- | ------- |
| PowerToys Workspaces | apps and positions | Windows only, no terminals content |
| GNOME / KDE extensions, Hyprland helpers | one desktop well | one desktop only, young |
| tmux-resurrect, tmuxinator | terminal sessions | terminals only |
| Espanso, AutoHotkey | text and key macros | no scenes |

GNOME and KDE are adding session restore for apps that support it: xscene must add scenes, switching and macros,
not only "reopen after reboot".

## A scene
```toml
name = "work"
close_others = true
keep = ["music-player"]

[[terminal]]
app = "kitty"
cwd = "~/projects/demo"
tmux = "demo"
run = ["make test"]

[[app]]
id = "org.mozilla.firefox"
urls = ["https://example.org"]
workspace = 2

[[macro]]
after = "app:org.mozilla.firefox"
keys = ["ctrl+l", "text:example.org", "enter"]
```

## Features

| Feature | Milestone |
| ------- | --------- |
| Scenes: create, edit, load, close; terminal profiles (folder, commands, tabs, splits) | M1 |
| Apps with their files / folders / URLs | M1 |
| Snapshot of the current state into a scene | M2 |
| Window positions and workspaces (GNOME, KDE, Hyprland) | M2 |
| Close all but the scene and the keep list, with the closing popup | M3 |
| Automatic snapshot, offered again after a restart | M3 |
| Start-up apps: list, disable reversibly; close chosen apps at login | M4 |
| Macros: written, then recorded | M4-M5 |
| X11, Windows, Sway backends | M5 |

App internals (tabs, open documents beyond the arguments) stay the app's job; macros cover the rest.

## Closing popup
```text
Closing 3 apps...                 2 closed, 1 still open
  Editor    waiting (unsaved work?)
[ Force ]  [ Cancel ]
```
Apps are asked to close first, so they can save. `Force` kills (`SIGKILL` / `TerminateProcess`) after your click
only. Never touched: the desktop shell, xscene itself, running xcluster processes, the protected list.

## Windows placement

| Desktop | How | Limit |
| ------- | --- | ----- |
| GNOME Wayland | Shell extension (xmouse already has one) | new login after install, breaks on GNOME updates |
| KDE | KWin script / D-Bus | |
| Hyprland, Sway | their IPC | |
| X11 | EWMH | |
| Windows | Win32 | elevated windows refused |
| macOS | not a target | |

Finding the right window after a launch is the hard part: app id, process, title; single-instance apps reuse an
existing window.

## Terminals
The user's terminal through one driver each (kitty, WezTerm, Ptyxis / GNOME Terminal, Konsole, foot, Windows
Terminal...), with tmux for splits and resume when present.

## Macros
- Written: commands, keys, text, waits, "wait for this window".
- Recorded: inside terminals everywhere; global keys on X11 and Windows. Wayland gives no global key capture without
  the portal or a privileged device: later.
- Replay checks the focused window before sending, and stops on focus change.
- No password in a macro: a placeholder asks or reads the system keyring.

## Platforms

| Front-end | Linux | Windows | Android | Web | macOS |
| --------- | :---: | :-----: | :-----: | :-: | :---: |
| CLI, TTY, tray + Qt window | first | M5 | - | - | not a target |
| Remote trigger | - | - | later | later | - |

No APK or web in the first version `(assumed)`: a phone has no desktop to restore.

## Architecture
```text
include/xscene/ and src/xscene/
  core/        scene model, store, apply plan
  snapshot/
  apps/        launch/, match/, close/
  windows/     backend interface, gnome/, kde/, hyprland/, sway/, x11/, win32/
  terminal/    driver interface, one folder per terminal, tmux/
  macro/       script/, record/, replay/
  startup/     linux/, windows/
  ui/{gui,tty}/
extension/     GNOME Shell
tests/
```
Reused: xmouse (window control, input, GNOME extension) and xdesk (input injection) through libx `desktop`, `term`.

## Security
- A scene runs commands: a scene from elsewhere is shown and approved before its first load, again if it changes.
- Recording has a permanent indicator and a stop key; recordings are reviewed before saving.
- Start-up entries are disabled by an override, never deleted; `xscene startup restore` puts everything back.
- Login kill rules are opt-in, listed, with a delay to cancel.

## Risks

| Risk | Answer |
| ---- | ------ |
| Every desktop is a separate backend | 3 first, one interface, the rest later |
| Lost work on close | polite close, confirmation to force |
| Macros typing in the wrong window | focus check |
| Desktop updates break the extension | small extension, fallback without positions |

## Decisions

| Round | Decision |
| ----- | -------- |
| 1 | Name `xscene`; all features; all desktops, not macOS; disable start-up apps reversibly; your terminal + tmux |
| 2 | Polite close + popup with count, Force and Cancel; apps + files, macros for in-app input |

## Open points
- Multi-monitor changes between save and load: map by position `(assumed)`.
- Scene switching by hotkey: global shortcuts differ per desktop.
