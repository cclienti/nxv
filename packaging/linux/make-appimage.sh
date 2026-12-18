#!/usr/bin/env bash
# Makes NxV-<version>-x86_64.AppImage from a build of NxV configured with
# -DCMAKE_INSTALL_PREFIX=/usr. Qt is taken from the qmake first in PATH (or
# $QMAKE), and Qwt from QWT_PREFIX. The AppImage needs a glibc at least as
# recent as the one of the machine that builds it: build on an old distro.
#
# Usage: packaging/linux/make-appimage.sh BUILD_DIR QWT_PREFIX OUTPUT_DIR
set -euo pipefail

build=$(realpath "$1")
qwt=$(realpath "$2")
out=$(realpath -m "$3")
src=$(cd "$(dirname "$0")/../.." && pwd)
tools=$build/appimage-tools
appdir=$build/AppDir

fetch() {
    [[ -x $tools/$1 ]] && return
    curl -fsSL --retry 5 --retry-all-errors -o "$tools/$1" "$2"
    chmod +x "$tools/$1"
}
mkdir -p "$tools" "$out"
fetch linuxdeploy \
    https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage
fetch linuxdeploy-plugin-qt \
    https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-x86_64.AppImage
fetch appimagetool \
    https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage

version=$(sed -n 's/^#define NXV_VERSION "\(.*\)"$/\1/p' "$build/generated/nxv_version.h")

rm -rf "$appdir"
DESTDIR=$appdir cmake --install "$build"

export APPIMAGE_EXTRACT_AND_RUN=1             # the tools are AppImages: run them without FUSE
export QMAKE=${QMAKE:-$(command -v qmake6 || command -v qmake)}
export QML_SOURCES_PATHS=$src/packaging/qml   # the QML modules of the 3D view
# Native Wayland as well as X11 (xcb), and offscreen to start without a display
# (the CI checks that the AppImage starts).
export EXTRA_PLATFORM_PLUGINS="libqwayland.so;libqoffscreen.so"
# linuxdeploy-plugin-qt only bundles the Wayland EGL client plugin, without
# which Qt Quick (the 3D view) has no OpenGL on Wayland, with this module.
export EXTRA_QT_MODULES=waylandcompositor
export LD_LIBRARY_PATH=$qwt/lib:$("$QMAKE" -query QT_INSTALL_LIBS)${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}
"$tools/linuxdeploy" --appdir "$appdir" --plugin qt \
    --desktop-file "$src/packaging/nxv.desktop" --icon-file "$src/packaging/nxv.png"

ARCH=x86_64 VERSION=$version "$tools/appimagetool" --no-appstream "$appdir" \
    "$out/NxV-$version-x86_64.AppImage"
