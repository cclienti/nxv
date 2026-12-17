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

} // namespace ImageOps
