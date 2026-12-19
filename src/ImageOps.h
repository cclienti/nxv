// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#pragma once

#include <QImage>
#include <QList>
#include <QPoint>
#include <QString>

#include <array>

// Pure image operations. They work on the two pixel formats NxV handles:
//  - QImage::Format_Indexed8: one byte per pixel, displayed through a colour
//    table (gray levels by default, editable in the histogram window);
//  - QImage::Format_RGB32 / Format_ARGB32: one QRgb per pixel.
// Use toWorkingFormat() to bring any loaded image to one of them.
namespace ImageOps {

// True for an 8-bit image whose pixels are colour-table indices.
bool isIndexed(const QImage &image);

// Builds a 256-entry gray ramp colour table.
QList<QRgb> grayColorTable();

// Converts any image to Indexed8 (gray/indexed sources) or (A)RGB32.
QImage toWorkingFormat(const QImage &image);

// Reads an image file and converts it with toWorkingFormat().
// Returns a null image if the file cannot be decoded.
QImage readImage(const QString &path);

// Gamma correction: value = 255 * (value / 255) ^ (1 / gamma).
QImage gammaCorrected(const QImage &source, double gamma);

// Saturation adjustment of an RGB image (k = 1 leaves it unchanged,
// k = 0 gives gray levels). Indexed images are returned unchanged.
QImage saturationAdjusted(const QImage &source, double k);

// Stretches each channel to the full [0, 255] range, in place.
void normalize(QImage &image);

using ChannelHistogram = std::array<int, 256>;

struct Histogram {
    ChannelHistogram red{};
    ChannelHistogram green{};
    ChannelHistogram blue{};
};

// For indexed images the three channels hold the same index histogram.
Histogram histogram(const QImage &image);

// Inclusive range of levels. When min > max the range wraps around:
// it then selects [min, 255] and [0, max].
struct LevelRange {
    int min = 0;
    int max = 255;
    bool contains(int level) const;
};

// Value meaning "leave the pixel unchanged" in applyThreshold().
inline constexpr int KeepLevel = -1;

// Replaces each channel level by insideLevel when it is in the channel range
// and by outsideLevel otherwise (KeepLevel leaves it unchanged). Indexed
// images only use the red range.
void applyThreshold(QImage &image, int insideLevel, int outsideLevel,
                    const std::array<LevelRange, 3> &rgbRanges);

QImage transposed(const QImage &image);
QImage flippedTopBottom(const QImage &image);
QImage flippedLeftRight(const QImage &image);

// The pixels crossed by the segment [from, to] (Bresenham), from left to right
// for mostly horizontal segments and from top to bottom otherwise.
QList<QPoint> linePixels(QPoint from, QPoint to);

// Colour components a colour can be reduced to (e.g. for the 3D view height).
enum class Channel {
    Mean, // (R + G + B) / 3
    Red,
    Green,
    Blue,
    Luma,       // Y of YUV, ITU-R BT.601 as in JPEG: 0.299 R + 0.587 G + 0.114 B
    ChromaU,    // U (Cb - 128) of the same YUV, in [-127.5, 127.5]
    ChromaV,    // V (Cr - 128)
    Lightness,  // L* of CIE Lab (sRGB, D65 white), in [0, 100]
    LabA,       // a* (green - red), about [-86, 98] for sRGB colours
    LabB,       // b* (blue - yellow), about [-108, 95]
    Hue,        // HSV hue in degrees [0, 360); 0 for grays
    Saturation, // HSV saturation in [0, 255]
    Value,      // HSV value (max of R, G, B)
    HslSaturation, // HSL saturation in [0, 255]
    HslLightness,  // HSL lightness (max + min) / 2
    Chroma,        // C* of CIE LCh: sqrt(a*^2 + b*^2), about [0, 134] for sRGB colours
    LabHue,        // h of CIE LCh: angle of (a*, b*) in degrees [0, 360); 0 for grays
    CieX,          // X of CIE XYZ (D65), x 100: [0, 95.047] for sRGB colours
    CieY,          // Y of CIE XYZ: relative luminance, [0, 100]
    CieZ,          // Z of CIE XYZ: [0, 108.883]
};

struct ValueRange {
    double min;
    double max;
};

// The value of a channel for a colour, in the channel's natural unit.
double channelValue(QRgb color, Channel channel);

// The range channelValue() can take for a channel (a little wider for a*, b*,
// C*, X and Z).
ValueRange channelRange(Channel channel);

// Colour spaces shown as three channels (histogram and profile windows).
enum class ColorSpace { RGB, YUV, Lab, LCh, HSV, HSL, XYZ };

// The three channels of a colour space, e.g. Y, U, V.
std::array<Channel, 3> channels(ColorSpace space);

// The three channel values of a colour, as channelValue() would give them,
// converting the colour only once.
std::array<double, 3> colorSpaceValues(QRgb color, ColorSpace space);

// The distribution of one channel over an image: 256 bins spanning the range
// of the channel, and statistics of the exact values.
struct ChannelDistribution {
    ChannelHistogram bins{};
    ValueRange range{0, 255};
    double min = 0;
    double max = 0;
    double mean = 0;
    qint64 count = 0;
};

// The distributions of the three channels of a colour space. Indexed images
// give the distribution of their levels in each of the three.
std::array<ChannelDistribution, 3> distributions(const QImage &image, ColorSpace space);

} // namespace ImageOps
