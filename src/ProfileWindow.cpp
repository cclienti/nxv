// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#include "ProfileWindow.h"

#include "ImageDocument.h"
#include "ImageOps.h"

#include <QPen>
#include <QPolygonF>
#include <qwt_plot_curve.h>

#include <algorithm>

namespace {

QwtPlotCurve *createCurve(QwtPlot *plot, Qt::GlobalColor color)
{
    auto *curve = new QwtPlotCurve;
    curve->setStyle(QwtPlotCurve::Steps);
    curve->setPen(QPen(color));
    curve->attach(plot); // the plot owns its curves
    return curve;
}

QPoint clampedTo(QPoint p, const QImage &image)
{
    return {std::clamp(p.x(), 0, image.width() - 1), std::clamp(p.y(), 0, image.height() - 1)};
}

} // namespace

ProfileWindow::ProfileWindow(const ImageDocument *document, QWidget *parent)
    : QwtPlot(parent)
    , m_document(document)
    , m_redCurve(createCurve(this, Qt::red))
    , m_greenCurve(createCurve(this, Qt::green))
    , m_blueCurve(createCurve(this, Qt::blue))
{
    setWindowTitle(tr("NxV - Line Profile"));
    setAxisScale(QwtAxis::YLeft, 0, 260);
    setCanvasBackground(Qt::white);
    refresh();

    connect(m_document, &ImageDocument::imageChanged, this, [this] {
        if (isVisible())
            refresh();
    });
}

void ProfileWindow::setLine(QPoint from, QPoint to)
{
    m_from = from;
    m_to = to;
    if (isVisible())
        refresh();
}

void ProfileWindow::showEvent(QShowEvent *event)
{
    refresh();
    QwtPlot::showEvent(event);
}

void ProfileWindow::refresh()
{
    setTitle(tr("Line Profile P1(%1,%2) P2(%3,%4)")
                 .arg(m_from.x())
                 .arg(m_from.y())
                 .arg(m_to.x())
                 .arg(m_to.y()));

    QPolygonF red, green, blue;
    const QImage &image = m_document->image();
    if (!image.isNull()) {
        const QList<QPoint> pixels =
            ImageOps::linePixels(clampedTo(m_from, image), clampedTo(m_to, image));
        for (qsizetype i = 0; i < pixels.size(); ++i) {
            const QRgb value = image.pixel(pixels[i]);
            red.append(QPointF(i, qRed(value)));
            green.append(QPointF(i, qGreen(value)));
            blue.append(QPointF(i, qBlue(value)));
        }
    }
    m_redCurve->setSamples(red);
    m_greenCurve->setSamples(green);
    m_blueCurve->setSamples(blue);
    replot();
}
