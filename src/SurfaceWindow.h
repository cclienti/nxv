// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#pragma once

#include <QWidget>

class ImageDocument;
class Q3DSurfaceWidgetItem;
class QCheckBox;
class QComboBox;
class QLabel;
class QQuickWidget;
class QSlider;
class QSurface3DSeries;

// Shows the image as a 3D surface (Qt Graphs): the level of each pixel is its
// height. Gray images use their levels, not their (false) colours; for
// colour images, the user chooses the channel (luma, R, L*, hue...).
class SurfaceWindow : public QWidget {
    Q_OBJECT

public:
    explicit SurfaceWindow(const ImageDocument *document, QWidget *parent = nullptr);

    // Asks for a file and saves the current view to it as an image.
    void exportView();
    // Restores the default camera.
    void resetView();

protected:
    void showEvent(QShowEvent *event) override;

private:
    void refresh();
    void updateDrawMode();

    const ImageDocument *m_document;
    QQuickWidget *m_quickWidget;
    Q3DSurfaceWidgetItem *m_graph;
    QSurface3DSeries *m_series;
    QComboBox *m_channelBox;
    QCheckBox *m_meshCheckBox;
    QSlider *m_stepSlider;
    QLabel *m_readout; // the selected point: (x, y): height
    QString m_exportPath;
};
