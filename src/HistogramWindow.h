// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#pragma once

#include "ImageDocument.h"

#include <QImage>
#include <QWidget>

#include <array>

class ColorTableWidget;
class HistogramPlot;
class QComboBox;
class QDial;
class QGroupBox;
class QLabel;

// Histograms of the image and the tools that edit its levels and colour
// table: gamma, saturation, normalisation, false colours and thresholding.
// The histograms of colour images can show the channels of RGB, YUV, Lab or
// HSV; thresholding works on RGB levels only.
class HistogramWindow : public QWidget {
    Q_OBJECT

public:
    explicit HistogramWindow(ImageDocument *document, QWidget *parent = nullptr);

    // Adds a colour table entry to the selection (Ctrl+click in the viewer).
    void selectColorIndex(int index);

private:
    QWidget *createColorTableGroup();
    QWidget *createRgbGroup();
    QWidget *createTransformGroup();
    QWidget *createThresholdGroup();
    QGroupBox *createHistogramGroup(HistogramPlot *plot);

    void onImageReplaced(ImageDocument::ColorTablePolicy policy);
    void onGammaChanged(int value);
    void onSaturationChanged(int value);
    void onRgbDialChanged();
    void onColorSelected(QRgb color);
    void onThresholdsChanged(HistogramPlot *source);
    void normalize();
    void setGrayColorTable(bool shuffled);
    void setRandomColorTable();
    void applyThreshold();

    // Sends an edited image to the document and makes it the source of the
    // gamma and saturation dials, which go back to 100%.
    void commit(const QImage &image);
    // Sends an image to the document and refreshes the histograms.
    void publish(const QImage &image);
    // Applies the gamma, then the saturation, of the dials to m_adjustSource.
    void applyAdjustments();
    // Applies the colour table being edited to the image.
    void commitColorTable();
    void updateHistograms();
    void resetDials();

    ImageDocument *m_document;

    // The image before gamma and saturation: the dials always compute from
    // it, so moving them back and forth does not accumulate rounding errors.
    QImage m_adjustSource;

    ColorTableWidget *m_colorTable;
    HistogramPlot *m_redPlot;
    HistogramPlot *m_greenPlot;
    HistogramPlot *m_bluePlot;
    std::array<QGroupBox *, 3> m_plotGroups;
    QComboBox *m_colorSpaceBox;
    QGroupBox *m_thresholdGroup;

    QDial *m_gammaDial;
    QLabel *m_gammaLabel;
    QDial *m_saturationDial;
    QLabel *m_saturationLabel;
    QDial *m_redDial;
    QDial *m_greenDial;
    QDial *m_blueDial;
    QLabel *m_redLabel;
    QLabel *m_greenLabel;
    QLabel *m_blueLabel;
    QDial *m_insideDial;
    QLabel *m_insideLabel;
    QDial *m_outsideDial;
    QLabel *m_outsideLabel;
};
