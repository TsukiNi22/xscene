# xscene

> [!TIP]
> Documentation [TsukiNi22/xscene](https://tsukini22.github.io/xscene/docs/) (v1.1.0).

Saves a working setup (terminals, apps, windows, macros) and brings it back.

### Table of Contents
 - [Features](#features)
 - [Dependencies](#dependencies)
 - [Packages](#packages)
 - [Quick Setup 1 (All)](#quick-setup---1-all)
 - [Quick Setup 2 (Limited)](#quick-setup---2-limited)
 - [Windows](#windows)
 - [Usage](#usage)
 - [Unit tests](#unit-tests)
 - [License](#license)

## Features
- **Scenes:** one TOML file, opened by one command.
- **Terminals:** folders, commands, tabs, splits and tmux sessions.
- **Apps:** files and URLs, window on its workspace and place.
- **Snapshot:** what is open now becomes a scene.
- **Macros:** keys, text and commands, written or recorded.
- **Start-up:** apps of the login listed, turned off, put back.
- **Clean-up:** other apps asked to close, killed only on your answer.
- **Restart:** the automatic snapshot is offered again.
- **Window and tray:** the same scenes, without a terminal (Qt).
- **Safe:** a scene from elsewhere is shown and approved before it runs.

## Dependencies
> [!CAUTION]
> This project's license does not apply to the content of the dependencies used by `xscene`.

| Name + Link | Status | Last Update |
| ----------- | ------ | ----------- |
| [libutils](https://github.com/TsukiNi22/libutils) | ![](https://github.com/TsukiNi22/libutils/actions/workflows/dispatch.yml/badge.svg) | ![](https://img.shields.io/github/last-commit/TsukiNi22/libutils) |
| [libx](https://github.com/TsukiNi22/libx) | ![](https://github.com/TsukiNi22/libx/actions/workflows/ci.yml/badge.svg) | ![](https://img.shields.io/github/last-commit/TsukiNi22/libx) |

Build requirements (only needed for the [Quick Setup 1](#quick-setup---1-all)):

| Name | Version | Fedora (`dnf`) | Debian/Ubuntu (`apt`) |
| ---- | ------- | -------------- | --------------------- |
| CMake | 3.20 | `cmake` | `cmake` |
| Clang | C++20 | `clang` | `clang` |
| libutils | 5.0 | `libutils` | `libutils` |
| libx | 0.7 | `libx libx-ui-dev` | `libx libx-ui-dev` |
| Qt (window, off with `-DXSCENE_GUI=OFF`) | 6.5 | `qt6-qtbase-devel` | `qt6-base-dev` |
| JSON and TOML headers | - | `json-devel tomlplusplus-devel` | `nlohmann-json3-dev libtomlplusplus-dev` |

## Packages
> [!NOTE]
> `xscene-pre` is the pre-release.

| File Name | Content |
| --------- | ------- |
| `xscene` | the program |

## Quick Setup - 1 (all)
> Setup into `/usr/local`

### Clone the repository
```bash
git clone https://github.com/TsukiNi22/xscene.git
cd xscene
```

### Build & install
```bash
export BUILD_DIR=build
cmake -S . -B $BUILD_DIR -DCMAKE_BUILD_TYPE=Optimized
sudo cmake --build $BUILD_DIR --target install --parallel $(nproc)
```

## Quick Setup - 2 (Limited)
> Setup into `/usr`

> [!WARNING]
> Only rpm, deb and Arch based distributions.

The script adds the package mirror, imports its key, then installs with `--install`.

```bash
curl -fsSL https://tsukini22.github.io/xscene/setup.sh | bash -s -- --install
```

Windows: see [Windows](#windows).

## Windows

Download from the [latest release](https://github.com/TsukiNi22/xscene/releases/latest) and check against `SHA256SUMS` (`Get-FileHash`):

| File | Install |
| ---- | ------- |
| `xscene-windows-x64-setup.exe` | run it: every user, administrator needed |
| `xscene-windows-x64.zip` | unzip, then `install.ps1`: one user |

```powershell
powershell -ExecutionPolicy Bypass -File .\install.ps1             # from the unzipped folder
powershell -ExecutionPolicy Bypass -File .\install.ps1 -Uninstall
```

> [!NOTE]
> The setup and the program are not signed: SmartScreen warns once (*More info*, then *Run anyway*).

**Cross build from Linux:** MinGW-w64 toolchain, `mingw64-libx*` and the `mingw64-` packages of the [dependencies](#dependencies).

```bash
cmake -S . -B build-win -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain/mingw-w64.cmake -DCMAKE_BUILD_TYPE=Optimized
cmake --build build-win --parallel 4
scripts/bundle_windows.sh --installer   # zip and setup.exe in dist/ (needs makensis)
```

**Limits on Windows:**
- Refused: elevated windows, start-up entries of every user, non ASCII entry names.
- Terminal passwords are found by their prompt only; pasted text is not recorded.
- `secret:` steps are not played: no keyring is read.
- `wt` and `tmux` are used only when installed; neither is shipped.

## Usage
```bash
xscene new work              # a starting scene
xscene edit work             # change it in $EDITOR
xscene load work --dry-run   # only say what would be done
xscene load work             # open its terminals and apps
xscene close work            # close what it opened, asked first
xscene snapshot now          # save what is open as a scene
xscene auto on               # save it regularly, from each login
xscene restore               # reopen what was there before the restart
xscene record work           # type, then Ctrl+] ends: saved as a macro
xscene record work --global  # record the keys of the desktop, in a window
xscene startup               # what starts with the session
xscene startup disable sync  # turn one off, "restore" puts it back
xscene login on              # at login, close the apps of login.close
xscene list                  # the scenes
xscene                       # the list, in the terminal
xscene --gui                 # the window and its tray icon
xscene --doctor              # what of this computer is usable
```

| Command | Effect |
| ------- | ------ |
| `show <scene>` | what it opens and runs |
| `remove <scene>` | delete it, asked first |
| `import <file>` | add a scene from elsewhere |
| `trust <scene>` | show and approve a changed scene |
| `watch` | the automatic snapshot, until stopped |
| `startup enable <name>` | put one entry back |
| `startup restore` | undo every `startup disable` |
| `login cancel` | stop the countdown of the login rules |

A scene, in `~/.config/xscene/scenes/work.toml`:
```toml
name = "work"
close_others = true        # other apps are asked to close
keep = ["music-player"]

[[terminal]]
cwd = "~/projects/app"
tmux = "app"
run = ["git status"]

[[app]]
id = "org.mozilla.firefox"
urls = ["https://example.org"]
workspace = 2

[[macro]]
after = "app:org.mozilla.firefox"
keys = ["ctrl+t", "text:example.org", "enter"]
```

| Macro step | Effect |
| ---------- | ------ |
| `ctrl+l`, `enter`, `f5` | keys pressed together |
| `text:...` | text typed |
| `wait:500ms`, `wait:2s` | pause |
| `window:<app or title>` | wait for that window, type there |
| `run:<command>` | command of the shell |
| `secret:<name>` | value read from the system keyring |

A recording is shown before saving, and terminal passwords become `secret:` steps.
With `--global`, other windows are recorded unless `Password next` is on.
`Ctrl+]` ends a terminal recording, the Stop button or `record.stop_key` a global one.

A macro stops when its window loses the focus. Store a secret, never write it in a scene:
```bash
secret-tool store --label=xscene xscene mail   # asks the value
```

Login rules, in `~/.config/xscene/settings.toml`:
```toml
[login]
close = ["org.example.Updater"]
delay = 15                  # seconds to cancel
```

> [!NOTE]
> Placing, closing other apps, snapshots and macros need GNOME, KDE, Hyprland, Sway, X11 or Windows.

> [!NOTE]
> On Wayland, macros type through `/dev/uinput` (see `--doctor`) and `--global` is not available.

> [!NOTE]
> Windows: elevated windows are refused, start-up entries of every user need an administrator.

> [!IMPORTANT]
> A forced close loses unsaved work. No option forces without asking.

On GNOME, enable the extension installed with `xscene`, after a new login:
```bash
gnome-extensions enable xscene@tsukini22.github.io
```

## Unit tests
```bash
cmake -S . -B build -DBUILD_TESTS=ON
cmake --build build --parallel $(nproc)
ctest --test-dir build --output-on-failure
```
Checks by hand: [docs/dev/MANUAL-TESTS.md](docs/dev/MANUAL-TESTS.md).

## License
[MIT](LICENSE), third parties: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)
