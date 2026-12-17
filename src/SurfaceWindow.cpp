// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#include "SurfaceWindow.h"

#include "ImageDocument.h"
#include "ImageOps.h"

#include <QCheckBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QImage>
#include <QMessageBox>
#include <QSlider>
#include <QVBoxLayout>

#include <qwt3d_function.h>
#include <qwt3d_io_gl2ps.h>
#include <qwt3d_surfaceplot.h>

#include <algorithm>

// Samples the image for the surface plot: (x, y) -> pixel level.
class ImageSurfaceFunction : public Qwt3D::Function {
public:
    explicit ImageSurfaceFunction(Qwt3D::SurfacePlot &plot) : Qwt3D::Function(plot) { }

    void setImage(const QImage &image) { m_image = image; }

    double operator()(double x, double y) override
    {
        if (m_image.isNull())
            return 0;
        // x is mirrored so that the default view shows the image the right
        // way round.
        const int px = std::clamp(m_image.width() - int(x), 0, m_image.width() - 1);
        const int py = std::clamp(int(y), 0, m_image.height() - 1);
        if (ImageOps::isIndexed(m_image))
            return m_image.pixelIndex(px, py);
        const QRgb rgb = m_image.pixel(px, py);
        return (qRed(rgb) + qGreen(rgb) + qBlue(rgb)) / 3.0;
    }

private:
    QImage m_image;
};

SurfaceWindow::SurfaceWindow(const ImageDocument *document, QWidget *parent)
    : QWidget(parent)
    , m_document(document)
    , m_plot(new Qwt3D::SurfacePlot)
    , m_function(std::make_unique<ImageSurfaceFunction>(*m_plot))
    , m_meshCheckBox(new QCheckBox(tr("Mesh")))
    , m_stepSlider(new QSlider(Qt::Vertical))
{
    setWindowTitle(tr("NxV - 3D View"));
    resize(600, 512);

    m_stepSlider->setRange(1, 32);
    m_stepSlider->setValue(6);
    m_stepSlider->setToolTip(tr("Sampling step, in pixels"));

    auto *controls = new QVBoxLayout;
    controls->addWidget(m_meshCheckBox);
    controls->addWidget(m_stepSlider, 1, Qt::AlignHCenter);
    auto *layout = new QHBoxLayout(this);
    layout->addWidget(m_plot, 1);
    layout->addLayout(controls);

    m_plot->setTitle(tr("3D Image Display"));
    m_plot->setTitleFont(font().family(), 12);
    m_plot->setCoordinateStyle(Qwt3D::FRAME);
    m_plot->setOrtho(true);
    for (auto &axis : m_plot->coordinates()->axes) {
        axis.setMajors(5);
        axis.setMinors(4);
    }
    m_plot->coordinates()->setGridLinesColor(Qwt3D::RGBA(0, 0, 0.5));
    m_plot->coordinates()->setLineWidth(1);
    m_plot->coordinates()->setNumberFont(font().family(), 10);
    m_plot->coordinates()->adjustNumbers(5);
    resetView();

    m_function->setMinZ(0);
    m_function->setMaxZ(255);

    connect(m_stepSlider, &QSlider::valueChanged, this, &SurfaceWindow::refresh);
    connect(m_meshCheckBox, &QCheckBox::toggled, this, &SurfaceWindow::refresh);
    connect(m_document, &ImageDocument::imageChanged, this, [this] {
        if (isVisible())
            refresh();
    });
}

SurfaceWindow::~SurfaceWindow() = default;

void SurfaceWindow::exportView()
{
    if (!isVisible())
        return;
    const QString path =
        QFileDialog::getSaveFileName(this, tr("Export 3D View"), m_exportPath,
                                     tr("Encapsulated PostScript (*.eps);;PNG image (*.png)"));
    if (path.isEmpty())
        return;
    m_exportPath = path;

    const bool saved =
        QFileInfo(path).suffix().compare(u"png", Qt::CaseInsensitive) == 0
            ? m_plot->savePixmap(path, QStringLiteral("PNG"))
            : m_plot->saveVector(path, QStringLiteral("EPS"), Qwt3D::VectorWriter::NATIVE,
                                 Qwt3D::VectorWriter::BSPSORT);
    if (!saved)
        QMessageBox::warning(this, windowTitle(), tr("Could not save %1.").arg(path));
}

void SurfaceWindow::resetView()
{
    m_plot->setRotation(30, 0, 15 + 180);
    m_plot->setZoom(1);
}

void SurfaceWindow::showEvent(QShowEvent *event)
{
    refresh();
    QWidget::showEvent(event);
}

void SurfaceWindow::refresh()
{
    const QImage &image = m_document->image();
    if (image.isNull())
        return;

    const int step = m_stepSlider->value();
    m_function->setImage(image);
    m_function->setMesh(std::max(2, image.width() / step), std::max(2, image.height() / step));
    m_function->setDomain(0, image.width(), 0, image.height());
    // The style is used when the data is created: set it first.
    m_plot->setPlotStyle(m_meshCheckBox->isChecked() ? Qwt3D::FILLEDMESH : Qwt3D::FILLED);
    m_function->create();

    m_plot->createCoordinateSystem(Qwt3D::Triple(0, 0, 0),
                                   Qwt3D::Triple(image.width(), image.height(), 255));
    m_plot->update();
}
