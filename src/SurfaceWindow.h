// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#pragma once

#include <QWidget>

#include <memory>

class ImageDocument;
class ImageSurfaceFunction;
class QCheckBox;
class QSlider;

namespace Qwt3D {
class SurfacePlot;
}

// Shows the image as a 3D surface: the level of each pixel is its height.
class SurfaceWindow : public QWidget {
    Q_OBJECT

public:
    explicit SurfaceWindow(const ImageDocument *document, QWidget *parent = nullptr);
    ~SurfaceWindow() override;

    // Asks for a file and saves the current view to it (EPS or PNG).
    void exportView();
    // Restores the default orientation and zoom.
    void resetView();

protected:
    void showEvent(QShowEvent *event) override;

private:
    void refresh();

    const ImageDocument *m_document;
    Qwt3D::SurfacePlot *m_plot;
    std::unique_ptr<ImageSurfaceFunction> m_function;
    QCheckBox *m_meshCheckBox;
    QSlider *m_stepSlider;
    QString m_exportPath;
};
