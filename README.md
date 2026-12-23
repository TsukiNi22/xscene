# xscene

Saves a working setup (terminals, apps, windows, macros) and brings it back.

### Table of Contents
 - [Features](#features)
 - [Dependencies](#dependencies)
 - [Packages](#packages)
 - [Quick Setup 1 (All)](#quick-setup---1-all)
 - [Quick Setup 2 (Limited)](#quick-setup---2-limited)
 - [Usage](#usage)
 - [Unit tests](#unit-tests)
 - [License](#license)

## Features
- **Scenes:** one TOML file, opened by one command.
- **Terminals:** folders, commands, tabs, splits and tmux sessions.
- **Apps:** files and URLs, window on its workspace and place.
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
| libx | 0.6 | `libx` | `libx` |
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

## Usage
```bash
xscene new work              # a starting scene
xscene edit work             # change it in $EDITOR
xscene load work --dry-run   # only say what would be done
xscene load work             # open its terminals and apps
xscene list                  # the scenes
xscene                       # the list, in the terminal
xscene --doctor              # what of this computer is usable
```

| Command | Effect |
| ------- | ------ |
| `show <scene>` | what it opens and runs |
| `remove <scene>` | delete it, asked first |
| `import <file>` | add a scene from elsewhere |
| `trust <scene>` | show and approve a changed scene |

A scene, in `~/.config/xscene/scenes/work.toml`:
```toml
name = "work"

[[terminal]]
cwd = "~/projects/app"
tmux = "app"
run = ["git status"]

[[app]]
id = "org.mozilla.firefox"
urls = ["https://example.org"]
workspace = 2
```

> [!NOTE]
> Placing windows needs GNOME, KDE or Hyprland.

## Unit tests
```bash
cmake -S . -B build -DBUILD_TESTS=ON
cmake --build build --parallel $(nproc)
ctest --test-dir build --output-on-failure
```
Checks by hand: [docs/dev/MANUAL-TESTS.md](docs/dev/MANUAL-TESTS.md).

## License
[MIT](LICENSE)
