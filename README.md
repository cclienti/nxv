# NxV

NxV is a 2D image viewer for people who develop image processing algorithms.
It gives the tools needed to check their results:

- histograms, normalisation, gamma and saturation;
- colour table edition (false colours), kept while browsing a series of images;
- pixel values, line profiles and 3D projection of the image levels;
- crop, mirror, transpose and invert;
- automatic reload of the image when its file changes.

Everything is driven from the keyboard: press **F1** in NxV for the list of
commands, or see [resources/help.md](resources/help.md).

```
nxv [options] [files...]
nxv -z1.5 -w512 -h512 results/*.png
```

## Screenshots

The line profile of an image, along a segment drawn with the mouse:

![An image and its line profile](docs/screenshots/profile.png)

The histogram window, with the colour table, gamma, saturation and
thresholding, and the 3D view, where the height is a channel of the image:

<p>
  <img src="docs/screenshots/histogram.png" alt="Histogram window" height="480">
  <img src="docs/screenshots/3dview.png" alt="3D view of the image levels" height="480">
</p>

Without a file, NxV opens on its start image:

![NxV start window](docs/screenshots/startup.png)

## Building

NxV needs a C++20 compiler, CMake 3.21+, Qt 6.5+ and [Qwt](https://qwt.sourceforge.io)
6.2+. The 3D view also needs Qt Graphs (Qt 6.12+); without it NxV is built
without the 3D view.

On Fedora:

```sh
sudo dnf install cmake ninja-build gcc-c++ qt6-qtbase-devel qwt-qt6-devel qt6-qtgraphs-devel
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build
sudo cmake --install build
```

CMake options:

| Option | Default | Effect |
|---|---|---|
| `NXV_SURFACE_VIEW` | `AUTO` | `ON` requires Qt Graphs, `OFF` builds without the 3D view |
| `NXV_BUILD_TESTS` | `ON` | Builds the unit tests |
| `NXV_VERSION` | from git | Forces the version string |
| `QWT_INCLUDE_DIR`, `QWT_LIBRARY` | found automatically | Location of Qwt |

## Versions

The version comes from git: releases are tags named `v<version>`, and each
build runs `git describe`. Between releases it reads like
`0.63-4-g1a2b3c4` (4 commits after v0.63), with `-dirty` when there are
uncommitted changes. To release:

```sh
git tag -a v0.63 -m "NxV 0.63"
git archive --prefix=nxv-0.63/ -o nxv-0.63.tar.gz v0.63
```

Archives made with `git archive` keep the version in the `VERSION` file.

## Packages

The CI (`.github/workflows/build.yml`) builds and tests NxV at each push and
makes, as artifacts of the run:

- `NxV-<version>-x86_64.AppImage`, for Linux. It is built on Ubuntu 22.04 with
  Qt from the Qt online repository, and runs on distributions with glibc 2.35
  or later. It works on X11 and Wayland.
- `nxv-<version>-1.fc45.x86_64.rpm`, for Fedora 45, and its source RPM, which
  rebuilds on other RPM distributions with `rpmbuild --rebuild`. They are built
  in a Fedora container with `packaging/rpm/make-rpm.sh`.
- `NxV-<version>-setup-x64.exe`, an installer for Windows, and
  `NxV-<version>-x64-portable.zip`. They are built with MSYS2 (MinGW, and the
  Qt and Qwt packages of MSYS2).

Pushing a `v<version>` tag also makes a draft GitHub release with these files:
check it, then publish it from the Releases page.

The scripts can be run by hand: `packaging/linux/build-qwt.sh` and
`packaging/linux/make-appimage.sh` on Linux, `packaging/windows/deploy.sh` in
an MSYS2 UCRT64 shell then Inno Setup on `packaging/windows/nxv.iss` on Windows.

For Fedora and other RPM distributions, `packaging/rpm/make-rpm.sh [OUTPUT_DIR]`
builds the source and binary RPMs from the git checkout (it needs `rpmbuild`
and the build requirements of `packaging/rpm/nxv.spec.in`). Their version comes
from `git describe`, like the AppImage's, so a release needs only a tag: no
file has to be edited.

## Source layout

| Path | Content |
|---|---|
| `src/ImageOps.*` | Image operations (histogram, gamma, threshold, colour spaces...): pure functions, unit tested |
| `src/ImageDocument.*` | The image shared by all windows; signals its changes |
| `src/ViewerWindow.*` | Main window: file list, keyboard commands, tool windows |
| `src/ImageView.*` | Canvas of the main window: zoomed display and mouse handling |
| `src/HistogramWindow.*`, `HistogramPlot.*`, `ColorTableWidget.*` | Histogram and colour tools |
| `src/ChannelNames.*` | Names of the colour channels and spaces shown in the windows |
| `src/ProfileWindow.*` | Line profile (Qwt) |
| `src/SurfaceWindow.*` | 3D view (Qt Graphs) |
| `src/FileListWindow.*` | File list |
| `tests/` | Unit tests (Qt Test) |
| `resources/` | Images and help page compiled in the executable |
| `packaging/` | Desktop entry and icon; AppImage (`linux/`), RPM (`rpm/`) and Windows installer (`windows/`) scripts |
| `.github/workflows/` | CI: build, tests and packages |

The code is formatted with `clang-format` (see `.clang-format`).

## License

Copyright (c) 2006-2026 Christophe Clienti.

NxV is free software: you can redistribute it and/or modify it under the terms
of the GNU General Public License as published by the Free Software Foundation,
either version 2 of the License, or (at your option) any later version. See
[COPYING](COPYING).
