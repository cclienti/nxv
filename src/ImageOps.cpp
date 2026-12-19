// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#include "ImageOps.h"

#include <QImageReader>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <numbers>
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

namespace {

// sRGB component in [0, 255] to linear light in [0, 1] (precomputed).
double linearized(int component)
{
    static const std::array<double, 256> table = [] {
        std::array<double, 256> t;
        for (int i = 0; i < 256; ++i) {
            const double c = i / 255.0;
            t[i] = c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
        }
        return t;
    }();
    return table[component];
}

struct Xyz {
    double x, y, z;
};

// sRGB -> CIE XYZ (D65), with Y in [0, 1].
Xyz toXyz(QRgb color)
{
    const double r = linearized(qRed(color));
    const double g = linearized(qGreen(color));
    const double b = linearized(qBlue(color));
    return {0.4124564 * r + 0.3575761 * g + 0.1804375 * b,
            0.2126729 * r + 0.7151522 * g + 0.0721750 * b,
            0.0193339 * r + 0.1191920 * g + 0.9503041 * b};
}

struct Lab {
    double l, a, b;
};

// sRGB -> CIE XYZ (D65) -> CIE Lab, relative to the D65 white point.
Lab toLab(QRgb color)
{
    const Xyz xyz = toXyz(color);
    const double x = xyz.x / 0.95047;
    const double y = xyz.y;
    const double z = xyz.z / 1.08883;

    const auto f = [](double t) {
        constexpr double epsilon = 216.0 / 24389.0;
        constexpr double kappa = 24389.0 / 27.0;
        return t > epsilon ? std::cbrt(t) : (kappa * t + 16.0) / 116.0;
    };
    const double fx = f(x), fy = f(y), fz = f(z);
    return {116.0 * fy - 16.0, 500.0 * (fx - fy), 200.0 * (fy - fz)};
}

// C* of CIE LCh.
double chroma(const Lab &lab)
{
    return std::hypot(lab.a, lab.b);
}

// h of CIE LCh, in degrees. Grays have no hue: their a* and b* are rounding
// errors, whose angle would be noise.
double labHue(const Lab &lab)
{
    if (chroma(lab) < 0.01)
        return 0;
    const double h = std::atan2(lab.b, lab.a) * 180 / std::numbers::pi;
    return h < 0 ? h + 360 : h;
}

// HSL saturation in [0, 255]: the spread of the components relative to the
// largest one their lightness allows.
double hslSaturation(QRgb color)
{
    const int r = qRed(color), g = qGreen(color), b = qBlue(color);
    const int max = std::max({r, g, b}), min = std::min({r, g, b});
    const int sum = max + min;
    if (max == min)
        return 0;
    return 255.0 * (max - min) / (sum <= 255 ? sum : 510 - sum);
}

double hue(QRgb color)
{
    const int r = qRed(color), g = qGreen(color), b = qBlue(color);
    const int max = std::max({r, g, b});
    const double delta = max - std::min({r, g, b});
    if (delta == 0)
        return 0;
    double h;
    if (max == r)
        h = (g - b) / delta;
    else if (max == g)
        h = 2 + (b - r) / delta;
    else
        h = 4 + (r - g) / delta;
    h *= 60;
    return h < 0 ? h + 360 : h;
}

} // namespace

double channelValue(QRgb color, Channel channel)
{
    const double r = qRed(color), g = qGreen(color), b = qBlue(color);
    switch (channel) {
    case Channel::Mean:
        return (r + g + b) / 3;
    case Channel::Red:
        return r;
    case Channel::Green:
        return g;
    case Channel::Blue:
        return b;
    case Channel::Luma:
        return 0.299 * r + 0.587 * g + 0.114 * b;
    case Channel::ChromaU:
        return -0.168736 * r - 0.331264 * g + 0.5 * b;
    case Channel::ChromaV:
        return 0.5 * r - 0.418688 * g - 0.081312 * b;
    case Channel::Lightness: // clamped: white gives 100.0000x with rounded matrices
        return std::clamp(toLab(color).l, 0.0, 100.0);
    case Channel::LabA:
        return toLab(color).a;
    case Channel::LabB:
        return toLab(color).b;
    case Channel::Hue:
        return hue(color);
    case Channel::Saturation: {
        const double max = std::max({r, g, b});
        return max == 0 ? 0 : 255 * (max - std::min({r, g, b})) / max;
    }
    case Channel::Value:
        return std::max({r, g, b});
    case Channel::HslSaturation:
        return hslSaturation(color);
    case Channel::HslLightness:
        return (std::max({r, g, b}) + std::min({r, g, b})) / 2;
    case Channel::Chroma:
        return chroma(toLab(color));
    case Channel::LabHue:
        return labHue(toLab(color));
    case Channel::CieX:
        return 100 * toXyz(color).x;
    case Channel::CieY: // clamped: white gives 100.00001 with rounded matrices
        return std::min(100 * toXyz(color).y, 100.0);
    case Channel::CieZ:
        return 100 * toXyz(color).z;
    }
    return 0;
}

ValueRange channelRange(Channel channel)
{
    switch (channel) {
    case Channel::ChromaU:
    case Channel::ChromaV:
        return {-128, 128};
    case Channel::Lightness:
        return {0, 100};
    case Channel::LabA:
    case Channel::LabB:
        return {-128, 128};
    case Channel::Hue:
    case Channel::LabHue:
        return {0, 360};
    case Channel::Chroma:
        return {0, 140};
    case Channel::CieX:
    case Channel::CieY:
        return {0, 100};
    case Channel::CieZ:
        return {0, 110};
    default:
        return {0, 255};
    }
}

std::array<Channel, 3> channels(ColorSpace space)
{
    switch (space) {
    case ColorSpace::YUV:
        return {Channel::Luma, Channel::ChromaU, Channel::ChromaV};
    case ColorSpace::Lab:
        return {Channel::Lightness, Channel::LabA, Channel::LabB};
    case ColorSpace::LCh:
        return {Channel::Lightness, Channel::Chroma, Channel::LabHue};
    case ColorSpace::HSV:
        return {Channel::Hue, Channel::Saturation, Channel::Value};
    case ColorSpace::HSL:
        return {Channel::Hue, Channel::HslSaturation, Channel::HslLightness};
    case ColorSpace::XYZ:
        return {Channel::CieX, Channel::CieY, Channel::CieZ};
    case ColorSpace::RGB:
        break;
    }
    return {Channel::Red, Channel::Green, Channel::Blue};
}

std::array<double, 3> colorSpaceValues(QRgb color, ColorSpace space)
{
    // Convert once for the spaces derived from CIE XYZ.
    if (space == ColorSpace::Lab) {
        const Lab lab = toLab(color);
        return {std::clamp(lab.l, 0.0, 100.0), lab.a, lab.b};
    }
    if (space == ColorSpace::LCh) {
        const Lab lab = toLab(color);
        return {std::clamp(lab.l, 0.0, 100.0), chroma(lab), labHue(lab)};
    }
    if (space == ColorSpace::XYZ) {
        const Xyz xyz = toXyz(color);
        return {100 * xyz.x, std::min(100 * xyz.y, 100.0), 100 * xyz.z};
    }
    const auto [c0, c1, c2] = channels(space);
    return {channelValue(color, c0), channelValue(color, c1), channelValue(color, c2)};
}

std::array<ChannelDistribution, 3> distributions(const QImage &image, ColorSpace space)
{
    std::array<ChannelDistribution, 3> result;
    const qint64 count = qint64(image.width()) * image.height();
    if (count == 0)
        return result;

    // Integer levels: the bins are the levels, and give the exact statistics.
    if (isIndexed(image) || space == ColorSpace::RGB) {
        const Histogram h = histogram(image);
        const std::array<const ChannelHistogram *, 3> levels = {&h.red, &h.green, &h.blue};
        for (int k = 0; k < 3; ++k) {
            ChannelDistribution &d = result[k];
            d.bins = *levels[k];
            d.count = count;
            const auto used = [](int n) { return n > 0; };
            d.min = std::find_if(d.bins.begin(), d.bins.end(), used) - d.bins.begin();
            d.max = 255 - (std::find_if(d.bins.rbegin(), d.bins.rend(), used) - d.bins.rbegin());
            qint64 sum = 0;
            for (int level = 0; level < 256; ++level)
                sum += qint64(d.bins[level]) * level;
            d.mean = double(sum) / double(count);
        }
        return result;
    }

    const std::array<Channel, 3> spaceChannels = channels(space);
    std::array<double, 3> sums{};
    for (int k = 0; k < 3; ++k) {
        result[k].range = channelRange(spaceChannels[k]);
        result[k].count = count;
        result[k].min = result[k].range.max;
        result[k].max = result[k].range.min;
    }
    for (int y = 0; y < image.height(); ++y) {
        const auto *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            const std::array<double, 3> values = colorSpaceValues(line[x], space);
            for (int k = 0; k < 3; ++k) {
                ChannelDistribution &d = result[k];
                const double v = values[k];
                // Bins centred on whole steps, so that neutral colours (0 for
                // U, V, a*, b*) fall in one bin despite rounding errors.
                const double position = (v - d.range.min) / (d.range.max - d.range.min) * 256;
                ++d.bins[std::clamp(int(std::floor(position + 0.5)), 0, 255)];
                d.min = std::min(d.min, v);
                d.max = std::max(d.max, v);
                sums[k] += v;
            }
        }
    }
    for (int k = 0; k < 3; ++k)
        result[k].mean = sums[k] / double(count);
    return result;
}

} // namespace ImageOps
