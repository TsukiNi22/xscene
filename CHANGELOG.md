# Changelog
All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

| Scope | Content |
| ----- | ------- |
| `In Progress` | Work that hasn't been completed yet (typically listed under [pre-release]) |
| `Added`       | New features, files, or sections introduced in this release |
| `Removed`     | Existing features, files, or sections that have been deleted |
| `Changed`     | Existing features or sections that were modified (behavior, structure, or content) |
| `Fixed`       | Bugs or issues that have been resolved |

---

## [v1.1.0] - 2026-12-25

### Added
- HTML documentation: technical page and project graph
- `record <scene>`: typed and pasted text becomes a macro, reviewed before saving
- `record --after <item>`: where the macro runs
- `record --global`: keys of the desktop, in a window (X11, Windows)
- `record.stop_key` in the settings, `ctrl+alt+end` by default
- Windows: packages and a zip, start-up entries of the Run keys and Startup folders
- Placing, closing, snapshots and macros on X11, Sway and Windows
- Windows: `xscene-windows-x64-setup.exe` (every user) and `install.ps1` in the zip (one user)
- Windows: both refuse a folder holding something else, their removal deletes only what they installed
- CI: the setup is installed, run and uninstalled on Windows before anything is published

### Changed
- Requires libx 0.8.1: its `x::term::KeyParser` keeps the answers of the terminal out of a recording
- An error is printed as `xscene: <what>`
- Windows zip: every dll is computed and checked, the Qt plugins and the licence texts are in it
- Windows: an update removes the files only the former version had, the start-up entries stay

### Fixed
- On X11, `--doctor`, a macro and `record --global` no longer crash when `xscene` ends.
- A crash at start, seen on Windows
- Snapshot: a terminal running tmux itself keeps its session and its folder
- tmux: a command ending with `;` or `\;` is typed as written
- tmux: a command over 4095 bytes is refused, the terminal would cut it
- Linux packages require libXtst, which the macros load on X11
- Windows: a `secret:` step says it is not played there, instead of asking for `secret-tool`
- Windows: the console reads and writes UTF-8
- `record`: text typed with the echo of the terminal off is never kept, a `secret:` step replaces it
- `record`: the answers of the terminal (position, colour, device, focus, mouse) are not steps
- `record --global`: the steps are editable before saving, with a warning about passwords

---

## [1.0.0]

### Added
- Macros of a scene: keys, text, waits, `window:`, `run:` and `secret:` steps, stopped when the focus leaves
- `startup`: list what starts with the session, disable an entry by an override, `enable` and `restore` it
- `login on|off`: at login, ask the apps of `login.close` to close, after `login.delay` seconds to cancel

## [0.3.0]

### Added
- `close_others` and `keep` in a scene: the other apps are asked to close, with a progress view; `Force` only on your answer
- `close <scene>`: close what the scene opened; `c` and `f` in the terminal interface
- Automatic snapshot of the session: `auto <on|off>`, `watch`, or `--gui --background` in the tray
- `restore`: open again what was there before the last restart, offered by the terminal interface and the window

---

## [0.2.0]

### Added
- `snapshot <scene>`: terminals (folder, tmux session) and apps (files, URLs) with their workspace and place; also `s` in the terminal interface
- `--gui`: window of the scenes and tray icon, built unless `-DXSCENE_GUI=OFF` (Qt 6.5)
- GNOME Shell extension, to list, place, move and close windows

---

## [0.1.0]

### Added
- Scenes in TOML: terminals (folders, commands, tabs, splits, tmux sessions) and apps (files, URLs, workspace, geometry)
- Commands `list`, `show`, `new`, `edit`, `load` (`--dry-run`), `remove`, `import`, `trust` and the terminal interface
- Approval of a scene from elsewhere before its first load, again when it changed
- Unit tests, packages (RPM, DEB, Arch), CI and `setup.sh`
- Idea document, architecture and roadmap (`docs/dev/`)
