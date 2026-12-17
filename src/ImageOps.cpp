// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#include "ImageOps.h"

#include <QImageReader>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <utility>

namespace ImageOps {

namespace {

using Lut = std::array<uchar, 256>;

uchar clampToByte(double value)
{
    return static_cast<uchar>(std::lround(std::clamp(value, 0.0, 255.0)));
}

// Calls fn(uchar *line) for each scan line of an indexed image.
template <typename Fn> void forEachIndexedLine(QImage &image, Fn fn)
{
    for (int y = 0; y < image.height(); ++y)
        fn(image.scanLine(y));
}

// Calls fn(QRgb &pixel) for each pixel of an (A)RGB32 image.
template <typename Fn> void forEachRgbPixel(QImage &image, Fn fn)
{
    for (int y = 0; y < image.height(); ++y) {
        auto *line = reinterpret_cast<QRgb *>(image.scanLine(y));
        std::for_each(line, line + image.width(), fn);
    }
}

QImage applyLut(const QImage &source, const Lut &lut)
{
    QImage result = source;
    if (isIndexed(result)) {
        forEachIndexedLine(result, [&](uchar *line) {
            std::transform(line, line + result.width(), line, [&](uchar v) { return lut[v]; });
        });
    } else {
        forEachRgbPixel(result, [&](QRgb &p) {
            p = qRgba(lut[qRed(p)], lut[qGreen(p)], lut[qBlue(p)], qAlpha(p));
        });
    }
    return result;
}

int thresholded(int level, const LevelRange &range, int insideLevel, int outsideLevel)
{
    const int replacement = range.contains(level) ? insideLevel : outsideLevel;
    return replacement == KeepLevel ? level : replacement;
}

template <typename Pixel> void transposeInto(const QImage &source, QImage &dest)
{
    for (int y = 0; y < source.height(); ++y) {
        const auto *src = reinterpret_cast<const Pixel *>(source.constScanLine(y));
        for (int x = 0; x < source.width(); ++x)
            reinterpret_cast<Pixel *>(dest.scanLine(x))[y] = src[x];
    }
}

} // namespace

bool isIndexed(const QImage &image)
{
    return image.format() == QImage::Format_Indexed8;
}

QList<QRgb> grayColorTable()
{
    QList<QRgb> table(256);
    for (int i = 0; i < 256; ++i)
        table[i] = qRgb(i, i, i);
    return table;
}

QImage toWorkingFormat(const QImage &image)
{
    switch (image.format()) {
    case QImage::Format_Invalid:
        return {};

    case QImage::Format_RGB32:
    case QImage::Format_ARGB32:
        return image;

    case QImage::Format_Indexed8:
    case QImage::Format_Mono:
    case QImage::Format_MonoLSB: {
        // Editing tools may write any index in [0, 255]: make sure each one
        // has a colour.
        QImage indexed = image.convertToFormat(QImage::Format_Indexed8);
        QList<QRgb> table = indexed.colorTable();
        const QList<QRgb> gray = grayColorTable();
        table.reserve(256);
        for (qsizetype i = table.size(); i < 256; ++i)
            table.append(gray[i]);
        indexed.setColorTable(table);
        return indexed;
    }

    case QImage::Format_Grayscale8:
    case QImage::Format_Grayscale16: {
        // Qt 6 loads gray images without colour table; NxV needs one to
        // display them in false colours.
        const QImage gray = image.convertToFormat(QImage::Format_Grayscale8);
        QImage indexed(gray.size(), QImage::Format_Indexed8);
        indexed.setColorTable(grayColorTable());
        indexed.setDotsPerMeterX(gray.dotsPerMeterX());
        indexed.setDotsPerMeterY(gray.dotsPerMeterY());
        for (int y = 0; y < gray.height(); ++y)
            std::memcpy(indexed.scanLine(y), gray.constScanLine(y), gray.width());
        return indexed;
    }

    default:
        return image.convertToFormat(image.hasAlphaChannel() ? QImage::Format_ARGB32
                                                             : QImage::Format_RGB32);
    }
}

QImage readImage(const QString &path)
{
    QImageReader reader(path);
    reader.setAutoTransform(true); // honour EXIF orientation
    return toWorkingFormat(reader.read());
}

QImage gammaCorrected(const QImage &source, double gamma)
{
    Lut lut;
    for (int i = 0; i < 256; ++i)
        lut[i] = clampToByte(255.0 * std::pow(i / 255.0, 1.0 / gamma));
    return applyLut(source, lut);
}

QImage saturationAdjusted(const QImage &source, double k)
{
    QImage result = source;
    if (isIndexed(result))
        return result;

    // Luma weights (ITU-R BT.601).
    constexpr double wr = 0.299, wg = 0.587, wb = 0.114;
    forEachRgbPixel(result, [&](QRgb &p) {
        const double r = qRed(p), g = qGreen(p), b = qBlue(p);
        const double r2 = r * (wr + (1 - wr) * k) + g * (wg * (1 - k)) + b * (wb * (1 - k));
        const double g2 = r * (wr * (1 - k)) + g * (wg + (1 - wg) * k) + b * (wb * (1 - k));
        const double b2 = r * (wr * (1 - k)) + g * (wg * (1 - k)) + b * (wb + (1 - wb) * k);
        p = qRgba(clampToByte(r2), clampToByte(g2), clampToByte(b2), qAlpha(p));
    });
    return result;
}

void normalize(QImage &image)
{
    struct Range {
        int min = 255;
        int max = 0;
        void add(int v)
        {
            min = std::min(min, v);
            max = std::max(max, v);
        }
        // Stretches v to [0, 255]; leaves constant channels unchanged.
        int stretch(int v) const { return max > min ? (v - min) * 255 / (max - min) : v; }
    };

    if (isIndexed(image)) {
        Range range;
        forEachIndexedLine(image, [&](uchar *line) {
            std::for_each(line, line + image.width(), [&](uchar v) { range.add(v); });
        });
        forEachIndexedLine(image, [&](uchar *line) {
            std::transform(line, line + image.width(), line,
                           [&](uchar v) { return static_cast<uchar>(range.stretch(v)); });
        });
        return;
    }

    Range red, green, blue;
    forEachRgbPixel(image, [&](QRgb &p) {
        red.add(qRed(p));
        green.add(qGreen(p));
        blue.add(qBlue(p));
    });
    forEachRgbPixel(image, [&](QRgb &p) {
        p = qRgba(red.stretch(qRed(p)), green.stretch(qGreen(p)), blue.stretch(qBlue(p)),
                  qAlpha(p));
    });
}

Histogram histogram(const QImage &image)
{
    Histogram h;
    if (isIndexed(image)) {
        for (int y = 0; y < image.height(); ++y) {
            const uchar *line = image.constScanLine(y);
            for (int x = 0; x < image.width(); ++x)
                ++h.red[line[x]];
        }
        h.green = h.red;
        h.blue = h.red;
        return h;
    }

    for (int y = 0; y < image.height(); ++y) {
        const auto *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            ++h.red[qRed(line[x])];
            ++h.green[qGreen(line[x])];
            ++h.blue[qBlue(line[x])];
        }
    }
    return h;
}

bool LevelRange::contains(int level) const
{
    if (min <= max)
        return level >= min && level <= max;
    return level >= min || level <= max;
}

void applyThreshold(QImage &image, int insideLevel, int outsideLevel,
                    const std::array<LevelRange, 3> &rgbRanges)
{
    const auto &[red, green, blue] = rgbRanges;

    if (isIndexed(image)) {
        forEachIndexedLine(image, [&](uchar *line) {
            std::transform(line, line + image.width(), line, [&](uchar v) {
                return static_cast<uchar>(thresholded(v, red, insideLevel, outsideLevel));
            });
        });
        return;
    }

    forEachRgbPixel(image, [&](QRgb &p) {
        p = qRgba(thresholded(qRed(p), red, insideLevel, outsideLevel),
                  thresholded(qGreen(p), green, insideLevel, outsideLevel),
                  thresholded(qBlue(p), blue, insideLevel, outsideLevel), qAlpha(p));
    });
}

QImage transposed(const QImage &image)
{
    QImage result(image.height(), image.width(), image.format());
    result.setColorTable(image.colorTable());
    if (isIndexed(image))
        transposeInto<uchar>(image, result);
    else
        transposeInto<QRgb>(image, result);
    return result;
}

QImage flippedTopBottom(const QImage &image)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
    return image.flipped(Qt::Vertical);
#else
    return image.mirrored(false, true);
#endif
}

QImage flippedLeftRight(const QImage &image)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
    return image.flipped(Qt::Horizontal);
#else
    return image.mirrored(true, false);
#endif
}

QList<QPoint> linePixels(QPoint from, QPoint to)
{
    QList<QPoint> pixels;
    const bool steep = std::abs(to.x() - from.x()) < std::abs(to.y() - from.y());

    // Walk along the major axis (x, or y for steep lines) by swapping
    // coordinates, so a single Bresenham loop handles both cases.
    auto major = [steep](QPoint p) { return steep ? p.y() : p.x(); };
    auto minor = [steep](QPoint p) { return steep ? p.x() : p.y(); };
    if (major(from) > major(to))
        std::swap(from, to);

    const int dMajor = major(to) - major(from);
    const int dMinor = std::abs(minor(to) - minor(from));
    const int minorStep = minor(to) > minor(from) ? 1 : -1;
    int error = 2 * dMinor - dMajor;
    int m = minor(from);

    pixels.reserve(dMajor + 1);
    for (int M = major(from); M <= major(to); ++M) {
        pixels.append(steep ? QPoint(m, M) : QPoint(M, m));
        if (error >= 0) {
            m += minorStep;
            error += 2 * (dMinor - dMajor);
        } else {
            error += 2 * dMinor;
        }
    }
    return pixels;
}

} // namespace ImageOps
