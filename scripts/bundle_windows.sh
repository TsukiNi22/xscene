#!/usr/bin/env bash
#
# Edition:
##  24/12/2026 by Tsukini
#
# File Name:
##  bundle_windows.sh
#
# File Description:
##  Cross compile xscene.exe (MinGW-w64), pack it with every dll it needs (stripped): dist/xscene-windows-x64.zip,
##  and with --installer the setup: dist/xscene-windows-x64-setup.exe (NSIS, LZMA)
#
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SYSROOT="${MINGW_SYSROOT:-/usr/x86_64-w64-mingw32/sys-root/mingw}"
BUILD="$ROOT/build-windows"
DIST="$ROOT/dist/xscene-windows-x64"
ZIP="$ROOT/dist/xscene-windows-x64.zip"
SETUP="$ROOT/dist/xscene-windows-x64-setup.exe"
OBJDUMP="${OBJDUMP:-x86_64-w64-mingw32-objdump}"
STRIP="${STRIP:-x86_64-w64-mingw32-strip}"
MAKENSIS="${MAKENSIS:-makensis}" # (mingw32-nsis)
JOBS="${JOBS:-2}"
BUILD_EXE=1
INSTALLER=0

# The dll of Windows itself (lower case, without extension): every other import has to come from the sysroot
SYSTEM_DLLS="advapi32|authz|bcrypt|bcryptprimitives|cfgmgr32|comctl32|comdlg32|credui|crypt32|d3d9|d3d11|d3d12|dbghelp"
SYSTEM_DLLS+="|dnsapi|dwmapi|dwrite|dxgi|gdi32|imm32|iphlpapi|kernel32|mpr|msimg32|msvcrt|mswsock|ncrypt|netapi32|ntdll"
SYSTEM_DLLS+="|ole32|oleacc|oleaut32|powrprof|propsys|psapi|rpcrt4|secur32|setupapi|shcore|shell32|shlwapi|ucrtbase"
SYSTEM_DLLS+="|user32|userenv|uxtheme|version|winhttp|wininet|winmm|ws2_32|wtsapi32"

usage() {
    echo "Usage: scripts/bundle_windows.sh [--no-build] [--installer]"
    echo "  --no-build   pack the xscene.exe already built at the root"
    echo "  --installer  also build the setup (NSIS: mingw32-nsis, MAKENSIS=<command> for another makensis)"
    echo "  JOBS=<n>     parallel build jobs (default 2)"
    exit 1
}

for arg in "$@"; do
    case "$arg" in
        --no-build) BUILD_EXE=0 ;;
        --installer) INSTALLER=1 ;;
        -h|--help) usage ;;
        *) echo "Error: unknown argument '$arg'" >&2; usage ;;
    esac
done

die() { echo "bundle_windows: $*" >&2; exit 1; }
[[ -d "$SYSROOT/bin" ]] || die "MinGW sysroot not found ($SYSROOT)"
[[ -f "$SYSROOT/lib/qt6/plugins/platforms/qwindows.dll" ]] || die "Qt 6 for MinGW missing: sudo dnf install mingw64-gcc-c++ mingw64-qt6-qtbase mingw64-openssl (+ mingw64-libx from the my-universe mirror)"
command -v "$OBJDUMP" > /dev/null || die "$OBJDUMP missing (mingw64-binutils)"
command -v zip > /dev/null || die "zip missing"
command -v "$STRIP" > /dev/null || die "$STRIP missing (mingw64-binutils)"
command -v rpm > /dev/null || die "rpm missing (licences of the shipped dlls)"
if [[ "$INSTALLER" -eq 1 ]]; then
    command -v "${MAKENSIS%% *}" > /dev/null || die "makensis missing (sudo dnf install mingw32-nsis)"
fi

# Build
if [[ "$BUILD_EXE" -eq 1 ]]; then
    cmake -S "$ROOT" -B "$BUILD" -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/toolchain/mingw-w64.cmake" -DCMAKE_BUILD_TYPE=Optimized
    cmake --build "$BUILD" --parallel "$JOBS"
fi
[[ -f "$ROOT/xscene.exe" ]] || die "xscene.exe not built"

# The exe, the Qt plugins it loads at run time, then every dll they import (recursively, from the sysroot)
rm -rf "$DIST"
mkdir -p "$DIST/platforms"
cp "$ROOT/xscene.exe" "$DIST/"
QT_PLUGINS="$SYSROOT/lib/qt6/plugins"
cp "$QT_PLUGINS/platforms/qwindows.dll" "$DIST/platforms/"
for folder in styles imageformats; do
    for plugin in "$QT_PLUGINS/$folder"/*.dll; do
        # The svg plugin needs Qt6Svg, which the program does not use: copied below only if something imports it
        [[ -f "$plugin" && "${plugin##*/}" != qsvg.dll ]] || continue
        mkdir -p "$DIST/$folder"
        cp "$plugin" "$DIST/$folder/"
    done
done

declare -A seen=()
collect() { # <file>...: copy every dll these import, and what those import
    local queue=("$@") file dll imports
    while [[ ${#queue[@]} -gt 0 ]]; do
        file="${queue[0]}"
        queue=("${queue[@]:1}")
        imports="$("$OBJDUMP" -p "$file" | sed -n 's/^\s*DLL Name: //p')"
        for dll in $imports; do
            [[ -n "${seen[$dll]:-}" ]] && continue
            seen[$dll]=1
            if [[ -f "$SYSROOT/bin/$dll" ]]; then
                cp "$SYSROOT/bin/$dll" "$DIST/"
                queue+=("$DIST/$dll")
            elif [[ ! "${dll,,}" =~ ^(($SYSTEM_DLLS)\.(dll|drv)|(api|ext)-ms-.+\.dll)$ ]]; then
                die "unresolved dll: $dll (imported by ${file##*/}), neither in $SYSROOT/bin nor a dll of Windows"
            fi
        done
    done
}

shopt -s nullglob
collect "$DIST/xscene.exe" "$DIST"/*/*.dll # every plugin, whatever it imports

# Plugins of the Qt modules the program ends up with
if [[ -f "$DIST/Qt6Svg.dll" ]]; then
    for plugin in imageformats/qsvg.dll iconengines/qsvgicon.dll; do
        [[ -f "$QT_PLUGINS/$plugin" ]] || die "Qt plugin missing: $plugin"
        mkdir -p "$DIST/${plugin%/*}"
        cp "$QT_PLUGINS/$plugin" "$DIST/$plugin"
        collect "$DIST/$plugin"
    done
fi
if [[ -f "$DIST/Qt6Network.dll" ]]; then
    mkdir -p "$DIST/tls"
    cp "$QT_PLUGINS"/tls/*.dll "$DIST/tls/"
    # OpenSSL is loaded at run time by the tls plugin (not imported)
    cp "$SYSROOT"/bin/libssl-*.dll "$SYSROOT"/bin/libcrypto-*.dll "$DIST/"
    collect "$DIST"/tls/*.dll "$DIST"/libssl-*.dll "$DIST"/libcrypto-*.dll
fi

# Licences of what is shipped: every package owning a shipped dll, its licence texts when the package has them
mkdir -p "$DIST/licenses"
declare -A packages=()
while IFS= read -r dll; do
    origin="$(find "$SYSROOT/bin" "$SYSROOT/lib/qt6/plugins" -name "$dll" -print -quit)"
    package="$(rpm -qf --qf '%{NAME}' "$origin")" || die "no package owns $dll: licence unknown"
    packages[$package]=1
done < <(find "$DIST" -name '*.dll' -printf '%f\n')
for package in "${!packages[@]}"; do
    rpm -q --qf '%{NAME} %{VERSION}: %{LICENSE} (%{URL})\n' "$package" >> "$DIST/licenses/THIRD_PARTY.txt"
    # A MinGW package without a licence file (openssl, zlib): the text of the native one is the same
    texts=""
    for owner in "$package" "${package#mingw64-}-libs" "${package#mingw64-}"; do
        texts="$(rpm -qL "$owner" 2> /dev/null)" && [[ -n "$texts" ]] && break
        texts=""
    done
    while IFS= read -r text; do
        [[ -f "$text" ]] && mkdir -p "$DIST/licenses/$package" && cp "$text" "$DIST/licenses/$package/"
    done <<< "$texts"
done
sort -o "$DIST/licenses/THIRD_PARTY.txt" "$DIST/licenses/THIRD_PARTY.txt"
cp "$ROOT/scripts/install.ps1" "$ROOT/LICENSE" "$ROOT/cmake/windows/xscene.ico" "$DIST/"
printf '[Paths]\nPlugins = .\n' > "$DIST/qt.conf"

# No debug symbols in what is shipped
find "$DIST" \( -name "*.dll" -o -name "*.exe" \) -exec "$STRIP" --strip-unneeded {} +

(cd "$ROOT/dist" && rm -f "$ZIP" && zip -qr "$ZIP" xscene-windows-x64)
echo "bundle_windows: $ZIP ($(du -h "$ZIP" | cut -f1))"

# Installer: the same files, LZMA solid
if [[ "$INSTALLER" -eq 1 ]]; then
    VERSION="$(sed -n 's/^project(${TARGET} VERSION \([0-9.]*\) .*/\1/p' "$ROOT/CMakeLists.txt")"
    [[ -n "$VERSION" ]] || die "version not found in CMakeLists.txt"
    # What the uninstaller removes: the files of the bundle, then their folders (deepest first, only when empty)
    FILES="$ROOT/dist/xscene-windows-x64-uninstall.nsh"
    {
        find "$DIST" -type f -printf '%P\n' | sed 's/\$/$$/g; s|/|\\|g; s/.*/Delete "$INSTDIR\\&"/'
        find "$DIST" -mindepth 1 -depth -type d -printf '%P\n' | sed 's/\$/$$/g; s|/|\\|g; s/.*/RMDir "$INSTDIR\\&"/'
    } > "$FILES"
    # shellcheck disable=SC2086 # MAKENSIS may be a command with its arguments (a wrapper)
    $MAKENSIS -V2 -DVERSION="$VERSION" -DSOURCE="$DIST" -DFILES="$FILES" -DOUTFILE="$SETUP" "$ROOT/packaging/windows/xscene.nsi"
    echo "bundle_windows: $SETUP ($(du -h "$SETUP" | cut -f1))"
fi
