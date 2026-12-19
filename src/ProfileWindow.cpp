// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#include "ProfileWindow.h"

#include "ChannelNames.h"
#include "ImageDocument.h"
#include "ImageOps.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPen>
#include <QPolygonF>
#include <QVBoxLayout>
#include <qwt_legend.h>
#include <qwt_plot.h>
#include <qwt_plot_curve.h>

#include <algorithm>

namespace {

QwtPlotCurve *createCurve(QwtPlot *plot)
{
    auto *curve = new QwtPlotCurve;
    curve->setStyle(QwtPlotCurve::Steps);
    curve->attach(plot); // the plot owns its curves
    return curve;
}

QPoint clampedTo(QPoint p, const QImage &image)
{
    return {std::clamp(p.x(), 0, image.width() - 1), std::clamp(p.y(), 0, image.height() - 1)};
}

} // namespace

ProfileWindow::ProfileWindow(const ImageDocument *document, QWidget *parent)
    : QWidget(parent)
    , m_document(document)
    , m_colorSpaceBox(new QComboBox)
    , m_plot(new QwtPlot)
    , m_curves{createCurve(m_plot), createCurve(m_plot), createCurve(m_plot)}
{
    setWindowTitle(tr("NxV - Line Profile"));

    for (ImageOps::ColorSpace space : ChannelNames::ColorSpaces)
        m_colorSpaceBox->addItem(ChannelNames::name(space), QVariant::fromValue(space));
    m_colorSpaceBox->setToolTip(tr("Channels of the displayed colours to plot"));
    auto *spaceLayout = new QHBoxLayout;
    spaceLayout->addWidget(new QLabel(tr("Channels:")));
    spaceLayout->addWidget(m_colorSpaceBox);
    spaceLayout->addStretch();

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(spaceLayout);
    layout->addWidget(m_plot, 1);

    m_plot->setCanvasBackground(Qt::white);
    m_plot->insertLegend(new QwtLegend, QwtPlot::RightLegend);
    refresh();

    connect(m_colorSpaceBox, &QComboBox::currentIndexChanged, this, &ProfileWindow::refresh);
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
    QWidget::showEvent(event);
}

void ProfileWindow::refresh()
{
    m_plot->setTitle(tr("Line Profile P1(%1,%2) P2(%3,%4)")
                         .arg(m_from.x())
                         .arg(m_from.y())
                         .arg(m_to.x())
                         .arg(m_to.y()));

    const auto space = m_colorSpaceBox->currentData().value<ImageOps::ColorSpace>();
    const auto channels = ImageOps::channels(space);

    // One scale for the three curves, covering the range of each channel.
    double min = 0, max = 0;
    for (int k = 0; k < 3; ++k) {
        const auto range = ImageOps::channelRange(channels[k]);
        min = std::min(min, range.min);
        max = std::max(max, range.max);
        m_curves[k]->setTitle(ChannelNames::name(channels[k]));
        m_curves[k]->setPen(QPen(ChannelNames::plotColor(channels[k])));
    }
    m_plot->setAxisScale(QwtAxis::YLeft, min, max + (max - min) / 50); // room above the max

    // Gray images are plotted through their colour table, as displayed.
    std::array<QPolygonF, 3> samples;
    const QImage &image = m_document->image();
    if (!image.isNull()) {
        const QList<QPoint> pixels =
            ImageOps::linePixels(clampedTo(m_from, image), clampedTo(m_to, image));
        for (qsizetype i = 0; i < pixels.size(); ++i) {
            const auto values = ImageOps::colorSpaceValues(image.pixel(pixels[i]), space);
            for (int k = 0; k < 3; ++k)
                samples[k].append(QPointF(i, values[k]));
        }
    }
    for (int k = 0; k < 3; ++k)
        m_curves[k]->setSamples(samples[k]);
    m_plot->replot();
}
