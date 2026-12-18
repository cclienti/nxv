#!/usr/bin/env bash
# Gathers nxv.exe and everything it needs to run outside MSYS2 in DEST_DIR,
# from a build made in an MSYS2 UCRT64 shell. The installer packs DEST_DIR.
#
# Usage: packaging/windows/deploy.sh BUILD_DIR DEST_DIR
set -euo pipefail

build=$1
dest=$2
src=$(cd "$(dirname "$0")/../.." && pwd)
msys_bin=$(cygpath -u "$MINGW_PREFIX")/bin

rm -rf "$dest"
mkdir -p "$dest"
cp "$build/nxv.exe" "$dest/"

# Qt libraries, plugins and the QML modules of the 3D view.
windeployqt6 --release --no-translations --qmldir "$src/packaging/qml" "$dest/nxv.exe"

# The Qt of MSYS2 looks for its QML modules in share/qt6/qml, relative to its
# DLLs: point it to the folders made by windeployqt instead. Without the QML
# modules, the 3D view crashes when it opens.
cat > "$dest/qt.conf" <<'EOF'
[Paths]
Prefix = .
Plugins = .
QmlImports = qml
EOF

# windeployqt only copies Qt: add the other MSYS2 DLLs that the deployed
# binaries load (Qwt, the MinGW runtime, ICU, libpng...), until none is missing.
while :; do
    missing=$(find "$dest" -name '*.exe' -o -name '*.dll' | xargs ldd 2>/dev/null |
        awk -v bin="$msys_bin/" 'index($3, bin) == 1 { print $3 }' | sort -u |
        while read -r dll; do
            [[ -e $dest/$(basename "$dll") ]] || echo "$dll"
        done)
    [[ -z $missing ]] && break
    echo "Adding:" $missing
    cp $missing "$dest/"
done
