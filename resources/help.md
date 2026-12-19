![NxV](:/images/start.png)

**NxV @NXV_VERSION@** — Copyright © 2006-2026 Christophe Clienti.
Free software under the GNU General Public License version 3 or later.

NxV is a 2D image viewer for people who develop image processing algorithms. It
gives the tools needed to check their results:

- pixel values, line profiles and a 3D view of the levels;
- histograms in RGB, YUV, CIE Lab, CIE LCh, HSV, HSL or CIE XYZ,
  normalisation, gamma and saturation;
- false colours, kept while browsing a series of images;
- crop, flips and transposition;
- automatic reload of the image when its file changes.

NxV is driven from the keyboard: press **F1** at any time to show or hide this
help. A keyboard summary is at the end.

## Opening images

Give the images on the command line, open them with **L**, or drop them on the
window. They form a list: **PageDown** / **PageUp** show the next / previous
one, **Home** / **End** the first / last, and **A** shows the list (click a name
to open it).

While browsing, NxV keeps the **false colours** (when the new image has the
same number of levels) and the **crop**, so a series of results can be
compared with the same settings.

When the file of the displayed image changes on disk (your program wrote a
new result), NxV reloads it, again with the same false colours and crop.
**Return** reloads it by hand; **Escape** goes back to the image as read from
its file, undoing every change but the zoom.

NxV reads every format supported by Qt: PNG, TIFF, PGM/PPM, BMP, JPEG... The
orientation stored by cameras (EXIF) is applied. Gray images, 1, 8 or 16 bits,
are shown as 8-bit levels with a colour table (16-bit levels are reduced to 8
bits); other images are shown in RGB.

## Command line

```
nxv [options] [files...]

  -z<f>, --zoom=<f>       set the zoom factor to f
  -w<n>, --width=<n>      set the window width to n image pixels
  -h<n>, --height=<n>     set the window height to n image pixels
  -RM, --delete-on-exit   DELETE the files given on the command line on exit
  -v, --version           print the version and exit
  --help                  print the help and exit
```

Example: `nxv -RM -z1.5 -w512 -h512 /tmp/results/*.png` starts with a zoom
factor of 1.5 and a 512 x 512 window, and deletes the images on exit, which
is handy for temporary images written by a test program.

## Looking at the image

| Action | Effect |
|---|---|
| Wheel, **+** / **-** | Zoom in / out around the view centre (the wheel is faster with Ctrl) |
| **F5** | Zoom factor 1, normal window size, and default 3D view |
| **O** / **U** | Maximise the window and fit the image / the image width in it |
| Left drag, arrows | Move the zoomed image |
| Right button | Show the coordinates and value of the pixel under the mouse |

The right button shows `x y ## value - file value ## zoom`: the second value is
the pixel as read from the file, to compare with your changes (it is not shown
once the geometry changed). In a crop, the coordinates in the full image come
first, those in the crop between parentheses.

From a zoom factor of 35, the value of each pixel is written on it.

## Changing the image

| Key | Effect |
|---|---|
| **I** | Invert the levels |
| **H** / **V** | Mirror around the horizontal / vertical axis |
| **T** | Transpose |
| **S** | Save the displayed image |
| **Escape** | Undo everything: back to the image as read from its file |

### Crop

Drag with the **middle button** to crop. With **Shift + middle drag**, the
selection stays on the image and can be adjusted before applying it:

| Key | Effect |
|---|---|
| Arrows | Move the selection (10 pixels with Ctrl) |
| Shift + Up / Right | Enlarge the selection vertically / horizontally |
| Shift + Down / Left | Shrink the selection vertically / horizontally |
| Space | Apply the crop |

**F2** saves the crop next to the source file, as
`name_Crop_x_y_height_width.ext`, with a `.txt` file holding its geometry and
an annotation you type. This builds sets of samples for tests.

## Histogram and colour tools (E)

**Colour table** (gray images): the 256 colours used to display the levels.
Click or drag to select entries, right click to clear the selection; the
**RGB** dials then set their colour. **Ctrl + left click** on the image selects
the level under the mouse. Only the levels used by the image are drawn.

| Button or dial | Effect |
|---|---|
| Reset | Restore the gray colour table |
| Shuffle Gray | Gray colour table in random order: close levels look different |
| Shuffle RGB | Random colours: shows regions of equal levels (labels, segmentations) |
| Norm | Stretch the levels (each channel for colour images) to 0-255 |
| Gamma, Saturation | Correct the image; the factors apply to the image as it was when the dial was first moved, so going back to 1.00 restores it |

**Histograms**: for colour images, the **Channels** list shows the channels of
RGB, YUV, CIE Lab, CIE LCh, HSV, HSL or CIE XYZ; hover a histogram title for
its definition. Outside RGB, the 256 bars cover the range of the channel (0 to
100 for L*, -128 to 128 for a*, 0 to 360 for the hues...) and a dashed line
marks 0 for the signed channels U, V, a* and b*.
Each histogram gives the min, max and mean of the channel.

**Threshold** (RGB levels only): left drag on a histogram moves the nearest
bound of the selection, right drag moves the whole selection; it wraps around
when min > max. **Apply** sets the levels inside the selection to the **In**
value and the others to the **Out** value; KEEP leaves them unchanged.

## Line profile (P)

Select a segment with **Ctrl + middle drag** on the image: the window plots
the channels along it, in RGB, YUV, CIE Lab, CIE LCh, HSV, HSL or CIE XYZ
(**Channels** list). Gray images are plotted with their displayed colours,
false colours included.

## 3D view (D)

The image as a surface: the height is the level of each pixel. For colour
images, the **Height** list chooses the channel: Y (luma, the default), U, V,
R, G, B, the mean of R, G and B, L*, a*, b*, C*, h (LCh), H, S, V (HSV), S, L
(HSL) or X, Y, Z (CIE XYZ). Gray images always use their levels, whatever their
false colours.

| Action | Effect |
|---|---|
| Left drag | Rotate |
| Right drag | Move |
| Wheel | Zoom |
| Slider | Sampling step of the surface, in pixels (smaller is finer but slower) |
| Mesh | Draw the grid lines |
| **F** (in the viewer) | Export the view as an image |
| **F5** (in the viewer) | Default view |

## Keyboard summary

| Key | Effect |
|---|---|
| PageDown / PageUp | Next / previous image, with the same false colours and crop |
| Home / End | First / last image |
| Return | Reload the image from its file, with the same false colours and crop |
| Escape | Restore the image as read from its file (keeps the zoom) |
| L / S | Open images / save the displayed image |
| F2 | Save the crop and an annotation next to the source file |
| + / - | Zoom in / out |
| F5 | Zoom factor 1 and default 3D view |
| O / U | Fit the image / its width in the maximised window |
| Arrows | Move the zoomed image (or the adjustable crop) |
| I | Invert the levels |
| H / V | Mirror around the horizontal / vertical axis |
| T | Transpose |
| A | Show / hide the file list |
| E | Show / hide the histogram and colour tools |
| P | Show / hide the line profile |
| D | Show / hide the 3D view |
| F | Export the 3D view as an image |
| F1 | Show / hide this help |
| Q | Quit |
