#!/usr/bin/env bash
# Builds Qwt (release only, without its Designer plugin, examples and OpenGL
# canvas) against the Qt whose qmake is first in PATH, and installs it in
# PREFIX. The CI uses it for the AppImage, with a Qt that has no Qwt package
# (on Windows, MSYS2 has one). Qwt is built with qmake: it has no CMake build.
#
# Usage: packaging/linux/build-qwt.sh PREFIX [VERSION]
set -euo pipefail

prefix=$1
version=${2:-6.3.0}
work=$(mktemp -d)

curl -fsSL --retry 5 --retry-all-errors -o "$work/qwt.tar.bz2" \
    "https://downloads.sourceforge.net/project/qwt/qwt/$version/qwt-$version.tar.bz2"
tar -xjf "$work/qwt.tar.bz2" -C "$work"
cd "$work/qwt-$version"

# The install prefix is set at the top of qwtconfig.pri, and the other install
# paths are derived from it there: replace it in place.
sed -i -E "s|^([[:space:]]*QWT_INSTALL_PREFIX[[:space:]]*=).*|\1 $prefix|" qwtconfig.pri
echo 'QWT_CONFIG -= QwtDesigner QwtExamples QwtPlayground QwtTests QwtOpenGL' >> qwtconfig.pri

qmake qwt.pro
make -j"$(nproc)"
make install
rm -rf "$work"
