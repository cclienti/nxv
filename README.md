# NxV

NxV is a 2D image viewer for people who develop image processing algorithms.
It gives the tools needed to check their results:

- histograms, normalisation, gamma and saturation;
- colour table edition (false colours), kept while browsing a series of images;
- pixel values, line profiles and 3D projection of the image levels;
- crop, mirror, transpose and invert;
- automatic reload of the image when its file changes.

Everything is driven from the keyboard: press **F1** in NxV for the list of
commands, or see [resources/help.html](resources/help.html).

```
nxv [options] [files...]
nxv -z1.5 -w512 -h512 results/*.png
```

## Building

NxV needs a C++20 compiler, CMake 3.21+, Qt 6.5+ and [Qwt](https://qwt.sourceforge.io)
6.2+. The 3D view also needs Qt Graphs (Qt 6.8+); without it NxV is built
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
| `packaging/` | RPM spec, desktop entry and the old (Qt 4) Windows installer script |

The code is formatted with `clang-format` (see `.clang-format`).

## License

Copyright (c) 2006-2026 Christophe Clienti.

NxV is free software: you can redistribute it and/or modify it under the terms
of the GNU General Public License as published by the Free Software Foundation,
either version 2 of the License, or (at your option) any later version. See
[COPYING](COPYING).
