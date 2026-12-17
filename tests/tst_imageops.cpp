// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#include "ImageOps.h"

#include <QTest>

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
