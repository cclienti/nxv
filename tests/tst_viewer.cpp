// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#include "HistogramWindow.h"
#include "ImageOps.h"
#include "ImageView.h"
#include "ProfileWindow.h"
#include "ViewerWindow.h"
#ifdef NXV_HAVE_SURFACE_VIEW
#include "SurfaceWindow.h"
#endif

#include <QApplication>
#include <QComboBox>
#include <QDial>
#include <QGroupBox>
#include <QMouseEvent>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

namespace {

template <typename Window> Window *toolWindow()
{
    for (QWidget *widget : QApplication::topLevelWidgets()) {
        if (auto *window = qobject_cast<Window *>(widget))
            return window;
    }
    return nullptr;
}

void sendMouse(QWidget *widget, QEvent::Type type, QPoint pos, Qt::MouseButton button,
               Qt::MouseButtons buttons, Qt::KeyboardModifiers modifiers = {})
{
    QMouseEvent event(type, pos, widget->mapToGlobal(pos), button, buttons, modifiers);
    QApplication::sendEvent(widget, &event);
}

} // namespace

class TestViewer : public QObject {
    Q_OBJECT

private slots:
    void init()
    {
        QVERIFY(m_dir.isValid());
        // A 4 x 3 gray image with levels 0..11, and a 2 x 2 colour image.
        QImage gray(4, 3, QImage::Format_Grayscale8);
        for (int i = 0; i < 12; ++i)
            gray.setPixel(i % 4, i / 4, qRgb(i, i, i));
        QVERIFY(gray.save(grayPath()));
        QImage color(2, 2, QImage::Format_RGB32);
        color.fill(qRgb(10, 20, 30));
        QVERIFY(color.save(colorPath()));
    }

    void cleanup()
    {
        for (QWidget *widget : QApplication::topLevelWidgets())
            widget->hide();
    }

    void splashWithoutFiles()
    {
        ViewerWindow viewer({});
        QVERIFY(!viewer.image().isNull());
        QCOMPARE(viewer.windowTitle(), QStringLiteral("NxV"));
    }

    void grayImagesAreIndexed()
    {
        ViewerWindow viewer({grayPath()});
        QCOMPARE(viewer.image().format(), QImage::Format_Indexed8);
        QCOMPARE(viewer.image().size(), QSize(4, 3));
        QCOMPARE(viewer.image().pixelIndex(3, 2), 11);
        QCOMPARE(viewer.windowTitle(), grayPath());
    }

    void transformationsAndRestore()
    {
        ViewerWindow viewer({grayPath()});
        QWidget *view = viewer.view();

        QTest::keyClick(view, Qt::Key_I);
        QCOMPARE(viewer.image().pixelIndex(0, 0), 255);
        QTest::keyClick(view, Qt::Key_Escape);
        QCOMPARE(viewer.image().pixelIndex(0, 0), 0);

        QTest::keyClick(view, Qt::Key_H); // top <-> bottom
        QCOMPARE(viewer.image().pixelIndex(0, 0), 8);
        QTest::keyClick(view, Qt::Key_Escape);
        QTest::keyClick(view, Qt::Key_V); // left <-> right
        QCOMPARE(viewer.image().pixelIndex(0, 0), 3);
        QTest::keyClick(view, Qt::Key_Escape);

        QTest::keyClick(view, Qt::Key_T);
        QCOMPARE(viewer.image().size(), QSize(3, 4));
        QCOMPARE(viewer.image().pixelIndex(2, 0), 8);
        QTest::keyClick(view, Qt::Key_Escape);
        QCOMPARE(viewer.image().size(), QSize(4, 3));
    }

    void navigation()
    {
        ViewerWindow viewer({grayPath(), colorPath()});
        QWidget *view = viewer.view();

        QTest::keyClick(view, Qt::Key_PageDown);
        QCOMPARE(viewer.windowTitle(), colorPath());
        QCOMPARE(viewer.image().format(), QImage::Format_RGB32);
        QTest::keyClick(view, Qt::Key_PageDown); // past the end: stays
        QCOMPARE(viewer.windowTitle(), colorPath());
        QTest::keyClick(view, Qt::Key_Home);
        QCOMPARE(viewer.windowTitle(), grayPath());
        QTest::keyClick(view, Qt::Key_PageUp); // before the start: stays
        QCOMPARE(viewer.windowTitle(), grayPath());
        QTest::keyClick(view, Qt::Key_End);
        QCOMPARE(viewer.windowTitle(), colorPath());
    }

    void cropWithMouseIsKeptOnReload()
    {
        ViewerWindow viewer({grayPath()});
        viewer.view()->setZoom(10);
        viewer.resize(300, 300);
        viewer.show();
        QVERIFY(QTest::qWaitForWindowExposed(&viewer));

        // At zoom 10 the image is 40 x 30 pixels, centred in the canvas.
        ImageView *view = viewer.view();
        const QPoint origin((view->width() - 40) / 2, (view->height() - 30) / 2);
        const auto at = [&](int x, int y) { return origin + QPoint(10 * x + 5, 10 * y + 5); };
        sendMouse(view, QEvent::MouseButtonPress, at(1, 1), Qt::MiddleButton, Qt::MiddleButton);
        sendMouse(view, QEvent::MouseMove, at(2, 2), Qt::NoButton, Qt::MiddleButton);
        sendMouse(view, QEvent::MouseButtonRelease, at(2, 2), Qt::MiddleButton, Qt::NoButton);

        QCOMPARE(viewer.image().size(), QSize(2, 2));
        QCOMPARE(viewer.image().pixelIndex(0, 0), 5);

        QTest::keyClick(view, Qt::Key_Return); // reload: the crop stays
        QCOMPARE(viewer.image().size(), QSize(2, 2));
        QTest::keyClick(view, Qt::Key_Escape);
        QCOMPARE(viewer.image().size(), QSize(4, 3));
    }

    void adjustableCropWithKeyboard()
    {
        ViewerWindow viewer({grayPath()});
        viewer.view()->setZoom(10);
        viewer.resize(300, 300);
        viewer.show();
        QVERIFY(QTest::qWaitForWindowExposed(&viewer));

        ImageView *view = viewer.view();
        const QPoint origin((view->width() - 40) / 2, (view->height() - 30) / 2);
        const auto at = [&](int x, int y) { return origin + QPoint(10 * x + 5, 10 * y + 5); };
        sendMouse(view, QEvent::MouseButtonPress, at(0, 0), Qt::MiddleButton, Qt::MiddleButton,
                  Qt::ShiftModifier);
        sendMouse(view, QEvent::MouseMove, at(1, 1), Qt::NoButton, Qt::MiddleButton,
                  Qt::ShiftModifier);
        sendMouse(view, QEvent::MouseButtonRelease, at(1, 1), Qt::MiddleButton, Qt::NoButton);
        QCOMPARE(view->pendingCrop(), QRect(0, 0, 2, 2));

        QTest::keyClick(view, Qt::Key_Right);                    // move
        QTest::keyClick(view, Qt::Key_Down);                     // move
        QTest::keyClick(view, Qt::Key_Right, Qt::ShiftModifier); // grow
        QCOMPARE(view->pendingCrop(), QRect(0, 1, 4, 2));

        QTest::keyClick(view, Qt::Key_Space);
        QVERIFY(!view->pendingCrop());
        QCOMPARE(viewer.image().size(), QSize(4, 2));
        QCOMPARE(viewer.image().pixelIndex(0, 0), 4);
    }

    void zoomKeys()
    {
        ViewerWindow viewer({grayPath()});
        QTest::keyClick(viewer.view(), Qt::Key_Plus);
        QCOMPARE(viewer.view()->zoom(), 1.12);
        QTest::keyClick(viewer.view(), Qt::Key_F5);
        QCOMPARE(viewer.view()->zoom(), 1.0);
    }

    void toolWindowsToggle()
    {
        ViewerWindow viewer({grayPath()});
        auto *histogram = toolWindow<HistogramWindow>();
        auto *profile = toolWindow<ProfileWindow>();
        QVERIFY(histogram && profile);

        QTest::keyClick(viewer.view(), Qt::Key_E);
        QVERIFY(histogram->isVisible());
        QTest::keyClick(viewer.view(), Qt::Key_E);
        QVERIFY(!histogram->isVisible());

        QTest::keyClick(viewer.view(), Qt::Key_P);
        QVERIFY(profile->isVisible());
        emit viewer.view()->profileLineSelected({0, 0}, {3, 2});
        QTest::keyClick(viewer.view(), Qt::Key_P);
        QVERIFY(!profile->isVisible());
    }

#ifdef NXV_HAVE_SURFACE_VIEW
    // Opens the 3D view and lets Qt Quick render it. The CI also runs this test
    // from the packaged Windows folder: it fails there when the package misses
    // what Qt Graphs loads at run time (QML modules, plugins).
    void surfaceView()
    {
        if (QGuiApplication::platformName() == u"offscreen"_s)
            QSKIP("The 3D view needs a graphics API, which the offscreen platform lacks");
        ViewerWindow viewer({grayPath()});
        viewer.show();
        auto *surface = toolWindow<SurfaceWindow>();
        QVERIFY(surface);

        QTest::keyClick(viewer.view(), Qt::Key_D);
        QVERIFY(surface->isVisible());
        QVERIFY(QTest::qWaitForWindowExposed(surface));
        QTest::qWait(1000); // a few frames
        QTest::keyClick(viewer.view(), Qt::Key_D);
        QVERIFY(!surface->isVisible());
    }
#endif

    void channelChoice()
    {
        ViewerWindow viewer({colorPath(), grayPath()});
        auto *histogram = toolWindow<HistogramWindow>();
        auto *profile = toolWindow<ProfileWindow>();
        auto *histogramSpaces = histogram->findChild<QComboBox *>();
        auto *profileSpaces = profile->findChild<QComboBox *>();
        QVERIFY(histogramSpaces && profileSpaces);
        QGroupBox *threshold = nullptr;
        for (auto *group : histogram->findChildren<QGroupBox *>())
            if (group->title() == u"Histogram Threshold")
                threshold = group;
        QVERIFY(threshold);

        QTest::keyClick(viewer.view(), Qt::Key_E);
        QVERIFY(histogramSpaces->isEnabled());
        histogramSpaces->setCurrentIndex(histogramSpaces->findText(u"YUV"_s));
        QVERIFY(!threshold->isEnabled()); // thresholds are RGB levels
        QVERIFY(histogram->findChildren<QGroupBox *>().constLast()->title() == u"V");
        histogramSpaces->setCurrentIndex(histogramSpaces->findText(u"RGB"_s));
        QVERIFY(threshold->isEnabled());

        // Gray images show their levels: no choice, thresholds available.
        histogramSpaces->setCurrentIndex(histogramSpaces->findText(u"HSV"_s));
        QTest::keyClick(viewer.view(), Qt::Key_PageDown);
        QVERIFY(!histogramSpaces->isEnabled());
        QVERIFY(threshold->isEnabled());

        QTest::keyClick(viewer.view(), Qt::Key_P);
        emit viewer.view()->profileLineSelected({0, 0}, {3, 2});
        profileSpaces->setCurrentIndex(profileSpaces->findText(u"CIE Lab"_s));
        QVERIFY(profile->isVisible());
    }

    void falseColorsAreKeptWhenBrowsing()
    {
        ViewerWindow viewer({grayPath(), grayPath()});
        auto *histogram = toolWindow<HistogramWindow>();
        QTest::keyClick(viewer.view(), Qt::Key_E);

        QPushButton *shuffle = nullptr;
        for (auto *button : histogram->findChildren<QPushButton *>())
            if (button->text() == u"Shuffle RGB")
                shuffle = button;
        QVERIFY(shuffle);
        shuffle->click();
        const QList<QRgb> falseColors = viewer.image().colorTable();
        QVERIFY(falseColors != ImageOps::grayColorTable());

        QTest::keyClick(viewer.view(), Qt::Key_PageDown);
        QCOMPARE(viewer.image().colorTable(), falseColors);

        QTest::keyClick(viewer.view(), Qt::Key_Escape); // restores the gray file colours
        QCOMPARE(viewer.image().colorTable(), ImageOps::grayColorTable());
    }

    // Each dial computes from the image as it was before any of them moved:
    // turning them back restores it, whatever the order of the moves.
    void gammaAndSaturationAreReversible()
    {
        ViewerWindow viewer({colorPath(), grayPath()});
        auto *histogram = toolWindow<HistogramWindow>();
        auto *gamma = histogram->findChild<QDial *>(u"gammaDial"_s);
        auto *saturation = histogram->findChild<QDial *>(u"saturationDial"_s);
        QVERIFY(gamma && saturation);
        QTest::keyClick(viewer.view(), Qt::Key_E);

        const QImage original = viewer.image();
        for (int value : {150, 250, 400, 300, 200})
            gamma->setValue(value);
        saturation->setValue(300);
        QVERIFY(viewer.image() != original);
        gamma->setValue(100);
        saturation->setValue(100);
        QCOMPARE(viewer.image(), original);

        QTest::keyClick(viewer.view(), Qt::Key_PageDown); // a gray image
        const QImage gray = viewer.image();
        for (int value : {400, 20, 300})
            gamma->setValue(value);
        gamma->setValue(100);
        QCOMPARE(viewer.image(), gray);
    }

    void reloadsChangedFile()
    {
        ViewerWindow viewer({grayPath()});
        QImage white(4, 3, QImage::Format_Grayscale8);
        white.fill(255);
        QVERIFY(white.save(grayPath()));
        QTRY_COMPARE(viewer.image().pixelIndex(0, 0), 255);
    }

private:
    QString grayPath() const { return m_dir.filePath(QStringLiteral("gray.png")); }
    QString colorPath() const { return m_dir.filePath(QStringLiteral("color.png")); }

    QTemporaryDir m_dir;
};

QTEST_MAIN(TestViewer)
#include "tst_viewer.moc"
