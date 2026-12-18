#!/usr/bin/env bash
# Builds the NxV source and binary RPMs from the current git checkout.
#
# Usage: packaging/rpm/make-rpm.sh [OUTPUT_DIR] [rpmbuild options...]
#
# The version comes from `git describe`, like the one shown by `nxv --version`:
# on the tag v0.70 it is 0.70; 3 commits later it is 0.70^3.g1a2b3c4, which
# RPM sorts after 0.70 and before the next release. Only committed changes are
# packaged. The spec and its changelog entry are written from nxv.spec.in, so
# a release only needs a new tag.
set -euo pipefail

src=$(git -C "$(dirname "$0")" rev-parse --show-toplevel)
out=$(realpath -m "${1:-$src/dist}")
shift $(( $# > 0 ? 1 : 0 ))

describe=$(git -C "$src" describe --tags --match 'v[0-9]*' HEAD)
version=${describe#v}
if [[ $version == *-*-g* ]]; then              # 0.70-3-g1a2b3c4
    base=${version%%-*}
    rest=${version#*-}
    version="$base^${rest%%-*}.${rest#*-}"
fi
date=$(LC_ALL=C git -C "$src" log -1 --format=%cd --date=format:'%a %b %d %Y' HEAD)

top=$(mktemp -d)
trap 'rm -rf "$top"' EXIT
mkdir -p "$top/SOURCES" "$top/SPECS"

git -C "$src" archive --prefix="nxv-$version/" -o "$top/SOURCES/nxv-$version.tar.gz" HEAD
sed -e "s/@VERSION@/$version/" \
    -e "s|@CHANGELOG@|* $date Christophe Clienti <cclienti@users.noreply.github.com> - $version-1\n- Release $describe: https://github.com/cclienti/nxv/releases/tag/${describe%%-*}\n|" \
    "$src/packaging/rpm/nxv.spec.in" > "$top/SPECS/nxv.spec"

rpmbuild -ba --define "_topdir $top" "$@" "$top/SPECS/nxv.spec"

mkdir -p "$out"
find "$top/RPMS" "$top/SRPMS" -name '*.rpm' -exec cp -v {} "$out" \;
