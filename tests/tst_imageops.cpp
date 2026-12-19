// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#include "ImageOps.h"

#include <QTest>

#include <cmath>

namespace {

// A width x 1 indexed image with the given levels.
QImage indexedRow(const QList<int> &levels)
{
    QImage image(int(levels.size()), 1, QImage::Format_Indexed8);
    image.setColorTable(ImageOps::grayColorTable());
    for (int x = 0; x < levels.size(); ++x)
        image.setPixel(x, 0, uint(levels[x]));
    return image;
}

QList<int> levels(const QImage &image)
{
    QList<int> result;
    for (int y = 0; y < image.height(); ++y)
        for (int x = 0; x < image.width(); ++x)
            result << image.pixelIndex(x, y);
    return result;
}

} // namespace

class TestImageOps : public QObject {
    Q_OBJECT

private slots:
    void grayscaleBecomesIndexed()
    {
        QImage gray(3, 2, QImage::Format_Grayscale8);
        gray.fill(0);
        gray.setPixel(2, 1, qRgb(200, 200, 200));

        const QImage indexed = ImageOps::toWorkingFormat(gray);
        QCOMPARE(indexed.format(), QImage::Format_Indexed8);
        QCOMPARE(indexed.colorTable(), ImageOps::grayColorTable());
        QCOMPARE(indexed.pixelIndex(2, 1), 200);
        QCOMPARE(indexed.pixelIndex(0, 0), 0);
    }

    void smallColorTableIsCompleted()
    {
        QImage image(1, 1, QImage::Format_Indexed8);
        image.setColorTable({qRgb(255, 0, 0), qRgb(0, 255, 0)});
        const QImage indexed = ImageOps::toWorkingFormat(image);
        QCOMPARE(indexed.colorCount(), 256);
        QCOMPARE(indexed.color(1), qRgb(0, 255, 0));
    }

    void colorBecomesRgb32()
    {
        QImage rgb(2, 2, QImage::Format_RGB888);
        rgb.fill(QColor(10, 20, 30));
        const QImage converted = ImageOps::toWorkingFormat(rgb);
        QCOMPARE(converted.format(), QImage::Format_RGB32);
        QCOMPARE(converted.pixel(1, 1), qRgb(10, 20, 30));

        QImage rgba(2, 2, QImage::Format_RGBA8888);
        rgba.fill(QColor(10, 20, 30, 40));
        QCOMPARE(ImageOps::toWorkingFormat(rgba).format(), QImage::Format_ARGB32);
    }

    void histogramOfIndexedImage()
    {
        const auto h = ImageOps::histogram(indexedRow({0, 5, 5, 255}));
        QCOMPARE(h.red[0], 1);
        QCOMPARE(h.red[5], 2);
        QCOMPARE(h.red[255], 1);
        QCOMPARE(h.green, h.red);
        QCOMPARE(h.blue, h.red);
    }

    void histogramOfRgbImage()
    {
        QImage image(2, 1, QImage::Format_RGB32);
        image.setPixel(0, 0, qRgb(1, 2, 3));
        image.setPixel(1, 0, qRgb(1, 4, 5));
        const auto h = ImageOps::histogram(image);
        QCOMPARE(h.red[1], 2);
        QCOMPARE(h.green[2], 1);
        QCOMPARE(h.green[4], 1);
        QCOMPARE(h.blue[5], 1);
    }

    void normalizeStretchesLevels()
    {
        QImage image = indexedRow({50, 75, 100});
        ImageOps::normalize(image);
        QCOMPARE(levels(image), (QList<int>{0, 127, 255}));

        QImage constant = indexedRow({7, 7});
        ImageOps::normalize(constant);
        QCOMPARE(levels(constant), (QList<int>{7, 7}));
    }

    void levelRangeWrapsAround()
    {
        const ImageOps::LevelRange plain{10, 20};
        QVERIFY(plain.contains(10) && plain.contains(20));
        QVERIFY(!plain.contains(9) && !plain.contains(21));

        const ImageOps::LevelRange wrapped{200, 10};
        QVERIFY(wrapped.contains(250) && wrapped.contains(5));
        QVERIFY(!wrapped.contains(100));
    }

    void thresholdIndexedImage()
    {
        QImage image = indexedRow({0, 10, 20, 30});
        ImageOps::applyThreshold(image, 255, ImageOps::KeepLevel,
                                 {ImageOps::LevelRange{10, 20}, {}, {}});
        QCOMPARE(levels(image), (QList<int>{0, 255, 255, 30}));
    }

    void thresholdRgbImageKeepsAlpha()
    {
        QImage image(1, 1, QImage::Format_ARGB32);
        image.setPixel(0, 0, qRgba(100, 150, 200, 128));
        ImageOps::applyThreshold(image, 255, 0,
                                 {ImageOps::LevelRange{0, 120}, ImageOps::LevelRange{0, 120},
                                  ImageOps::LevelRange{190, 210}});
        QCOMPARE(image.pixel(0, 0), qRgba(255, 0, 255, 128));
    }

    void gammaCorrection()
    {
        const QImage image = indexedRow({0, 64, 255});
        QCOMPARE(levels(ImageOps::gammaCorrected(image, 1.0)), levels(image));
        // 255 * sqrt(64 / 255) = 127.75
        QCOMPARE(levels(ImageOps::gammaCorrected(image, 2.0)), (QList<int>{0, 128, 255}));
    }

    void saturation()
    {
        QImage image(1, 1, QImage::Format_RGB32);
        image.setPixel(0, 0, qRgb(200, 100, 50));
        QCOMPARE(ImageOps::saturationAdjusted(image, 1.0).pixel(0, 0), qRgb(200, 100, 50));

        const QRgb gray = ImageOps::saturationAdjusted(image, 0.0).pixel(0, 0);
        QCOMPARE(qRed(gray), qGreen(gray));
        QCOMPARE(qGreen(gray), qBlue(gray));
    }

    void transposeAndFlips()
    {
        // 3 x 2:  1 2 3
        //         4 5 6
        QImage image(3, 2, QImage::Format_Indexed8);
        image.setColorTable(ImageOps::grayColorTable());
        for (int i = 0; i < 6; ++i)
            image.setPixel(i % 3, i / 3, uint(i + 1));

        const QImage t = ImageOps::transposed(image);
        QCOMPARE(t.size(), QSize(2, 3));
        QCOMPARE(levels(t), (QList<int>{1, 4, 2, 5, 3, 6}));
        QCOMPARE(t.colorTable(), image.colorTable());

        QCOMPARE(levels(ImageOps::flippedTopBottom(image)), (QList<int>{4, 5, 6, 1, 2, 3}));
        QCOMPARE(levels(ImageOps::flippedLeftRight(image)), (QList<int>{3, 2, 1, 6, 5, 4}));

        QImage rgb(2, 1, QImage::Format_RGB32);
        rgb.setPixel(0, 0, qRgb(1, 1, 1));
        rgb.setPixel(1, 0, qRgb(2, 2, 2));
        const QImage rgbT = ImageOps::transposed(rgb);
        QCOMPARE(rgbT.size(), QSize(1, 2));
        QCOMPARE(rgbT.pixel(0, 1), qRgb(2, 2, 2));
    }

    void channelValues_data()
    {
        QTest::addColumn<QRgb>("color");
        QTest::addColumn<ImageOps::Channel>("channel");
        QTest::addColumn<double>("expected");

        using C = ImageOps::Channel;
        const QRgb red = qRgb(255, 0, 0), green = qRgb(0, 255, 0), blue = qRgb(0, 0, 255);
        const QRgb white = qRgb(255, 255, 255), black = qRgb(0, 0, 0);
        const QRgb gray = qRgb(128, 128, 128);

        QTest::newRow("mean") << qRgb(30, 60, 90) << C::Mean << 60.0;
        QTest::newRow("red") << qRgb(30, 60, 90) << C::Red << 30.0;
        QTest::newRow("green") << qRgb(30, 60, 90) << C::Green << 60.0;
        QTest::newRow("blue") << qRgb(30, 60, 90) << C::Blue << 90.0;

        QTest::newRow("Y white") << white << C::Luma << 255.0;
        QTest::newRow("Y green") << green << C::Luma << 149.685;
        QTest::newRow("U white") << white << C::ChromaU << 0.0;
        QTest::newRow("U blue") << blue << C::ChromaU << 127.5;
        QTest::newRow("V white") << white << C::ChromaV << 0.0;
        QTest::newRow("V red") << red << C::ChromaV << 127.5;

        // Reference CIE Lab values of the sRGB colours (D65).
        QTest::newRow("L white") << white << C::Lightness << 100.0;
        QTest::newRow("a white") << white << C::LabA << 0.0;
        QTest::newRow("b white") << white << C::LabB << 0.0;
        QTest::newRow("L black") << black << C::Lightness << 0.0;
        QTest::newRow("L gray") << gray << C::Lightness << 53.585;
        QTest::newRow("a gray") << gray << C::LabA << 0.0;
        QTest::newRow("L red") << red << C::Lightness << 53.241;
        QTest::newRow("a red") << red << C::LabA << 80.092;
        QTest::newRow("b red") << red << C::LabB << 67.203;
        QTest::newRow("a green") << green << C::LabA << -86.183;
        QTest::newRow("b green") << green << C::LabB << 83.179;
        QTest::newRow("L blue") << blue << C::Lightness << 32.297;
        QTest::newRow("b blue") << blue << C::LabB << -107.860;

        QTest::newRow("H red") << red << C::Hue << 0.0;
        QTest::newRow("H yellow") << qRgb(255, 255, 0) << C::Hue << 60.0;
        QTest::newRow("H green") << green << C::Hue << 120.0;
        QTest::newRow("H blue") << blue << C::Hue << 240.0;
        QTest::newRow("H magenta") << qRgb(255, 0, 255) << C::Hue << 300.0;
        QTest::newRow("H gray") << gray << C::Hue << 0.0;
        QTest::newRow("S gray") << gray << C::Saturation << 0.0;
        QTest::newRow("S") << qRgb(100, 50, 50) << C::Saturation << 127.5;
        QTest::newRow("V") << qRgb(10, 200, 30) << C::Value << 200.0;

        QTest::newRow("HSL S red") << red << C::HslSaturation << 255.0;
        QTest::newRow("HSL S gray") << gray << C::HslSaturation << 0.0;
        QTest::newRow("HSL S dark") << qRgb(100, 50, 50) << C::HslSaturation << 85.0;
        QTest::newRow("HSL S light") << qRgb(200, 100, 100) << C::HslSaturation << 121.429;
        QTest::newRow("HSL L red") << red << C::HslLightness << 127.5;
        QTest::newRow("HSL L") << qRgb(10, 200, 30) << C::HslLightness << 105.0;

        // Reference CIE LCh values of the sRGB colours (D65).
        QTest::newRow("C red") << red << C::Chroma << 104.552;
        QTest::newRow("h red") << red << C::LabHue << 39.999;
        QTest::newRow("C green") << green << C::Chroma << 119.776;
        QTest::newRow("h green") << green << C::LabHue << 136.016;
        QTest::newRow("C blue") << blue << C::Chroma << 133.808;
        QTest::newRow("h blue") << blue << C::LabHue << 306.285;
        QTest::newRow("C white") << white << C::Chroma << 0.0;
        QTest::newRow("h white") << white << C::LabHue << 0.0;
        QTest::newRow("h gray") << gray << C::LabHue << 0.0;

        // Reference CIE XYZ values of the sRGB colours (D65), x 100.
        QTest::newRow("XYZ X white") << white << C::CieX << 95.047;
        QTest::newRow("XYZ Y white") << white << C::CieY << 100.0;
        QTest::newRow("XYZ Z white") << white << C::CieZ << 108.883;
        QTest::newRow("XYZ X red") << red << C::CieX << 41.246;
        QTest::newRow("XYZ Y red") << red << C::CieY << 21.267;
        QTest::newRow("XYZ Z blue") << blue << C::CieZ << 95.030;
        QTest::newRow("XYZ Y green") << green << C::CieY << 71.515;
        QTest::newRow("XYZ X black") << black << C::CieX << 0.0;
    }

    void channelValues()
    {
        QFETCH(QRgb, color);
        QFETCH(ImageOps::Channel, channel);
        QFETCH(double, expected);
        const double value = ImageOps::channelValue(color, channel);
        QVERIFY2(std::abs(value - expected) < 0.01,
                 qPrintable(QStringLiteral("%1 instead of %2").arg(value).arg(expected)));

        const auto [min, max] = ImageOps::channelRange(channel);
        QVERIFY(value >= min && value <= max);
    }

    void colorSpaceValuesMatchChannels()
    {
        const QRgb color = qRgb(200, 80, 30);
        using S = ImageOps::ColorSpace;
        for (auto space : {S::RGB, S::YUV, S::Lab, S::LCh, S::HSV, S::HSL, S::XYZ}) {
            const auto values = ImageOps::colorSpaceValues(color, space);
            const auto channels = ImageOps::channels(space);
            for (int k = 0; k < 3; ++k)
                QCOMPARE(values[k], ImageOps::channelValue(color, channels[k]));
        }
    }

    // The a*, b* of grays are rounding errors: their LCh hue must not be noise.
    void grayHasNoLabHue()
    {
        for (int level = 0; level < 256; ++level) {
            const QRgb gray = qRgb(level, level, level);
            QCOMPARE(ImageOps::channelValue(gray, ImageOps::Channel::LabHue), 0.0);
            QVERIFY(ImageOps::channelValue(gray, ImageOps::Channel::Chroma) < 0.01);
        }
    }

    void distributionsOfLevels()
    {
        QImage image(4, 1, QImage::Format_RGB32);
        image.setPixel(0, 0, qRgb(10, 0, 255));
        image.setPixel(1, 0, qRgb(20, 0, 255));
        image.setPixel(2, 0, qRgb(20, 0, 255));
        image.setPixel(3, 0, qRgb(50, 0, 255));
        const auto [red, green, blue] = ImageOps::distributions(image, ImageOps::ColorSpace::RGB);
        QCOMPARE(red.bins[20], 2);
        QCOMPARE(red.min, 10.0);
        QCOMPARE(red.max, 50.0);
        QCOMPARE(red.mean, 25.0);
        QCOMPARE(red.count, 4);
        QCOMPARE(green.max, 0.0);
        QCOMPARE(blue.min, 255.0);

        // Indexed images: the levels, whatever the colour space.
        const auto levels =
            ImageOps::distributions(indexedRow({0, 5, 5, 255}), ImageOps::ColorSpace::Lab);
        QCOMPARE(levels[0].bins[5], 2);
        QCOMPARE(levels[2].max, 255.0);
        QCOMPARE(levels[1].range.max, 255.0);
    }

    void distributionsOfColorChannels()
    {
        QImage image(2, 1, QImage::Format_RGB32);
        image.setPixel(0, 0, qRgb(255, 255, 255)); // L* 100, a* 0
        image.setPixel(1, 0, qRgb(0, 0, 0));       // L* 0, a* 0
        const auto [l, a, b] = ImageOps::distributions(image, ImageOps::ColorSpace::Lab);
        QCOMPARE(l.range.min, 0.0);
        QCOMPARE(l.range.max, 100.0);
        QCOMPARE(l.bins[0], 1);
        QCOMPARE(l.bins[255], 1); // 100 is the end of the range: last bin
        QCOMPARE(l.mean, 50.0);
        QCOMPARE(a.bins[128], 2); // a* = 0 is the middle bin of [-128, 128]
        QVERIFY(std::abs(a.min) < 0.01 && std::abs(a.max) < 0.01);
        QCOMPARE(b.count, 2);
    }

    void linePixels()
    {
        QCOMPARE(ImageOps::linePixels({0, 0}, {3, 0}),
                 (QList<QPoint>{{0, 0}, {1, 0}, {2, 0}, {3, 0}}));
        QCOMPARE(ImageOps::linePixels({0, 2}, {0, 0}), (QList<QPoint>{{0, 0}, {0, 1}, {0, 2}}));
        QCOMPARE(ImageOps::linePixels({2, 2}, {0, 0}), (QList<QPoint>{{0, 0}, {1, 1}, {2, 2}}));
        QCOMPARE(ImageOps::linePixels({0, 0}, {4, 2}).size(), 5);
        QCOMPARE(ImageOps::linePixels({0, 0}, {4, 2}).last(), QPoint(4, 2));
        QCOMPARE(ImageOps::linePixels({1, 1}, {1, 1}), (QList<QPoint>{{1, 1}}));
    }
};

QTEST_GUILESS_MAIN(TestImageOps)
#include "tst_imageops.moc"
