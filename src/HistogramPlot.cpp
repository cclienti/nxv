// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#include "HistogramPlot.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPen>

#include <algorithm>
#include <cstdlib>

namespace {

// Plot geometry, in pixels. One pixel column per level.
constexpr int Origin = 10;     // left and bottom margin of the axes
constexpr int BarHeight = 150; // height of the tallest bar
constexpr int AxisLength = 270;
constexpr int StatsX = 270;

} // namespace

HistogramPlot::HistogramPlot(QColor barColor, QWidget *parent)
    : QWidget(parent), m_barColor(barColor)
{
}

QSize HistogramPlot::sizeHint() const
{
    return {380, 200};
}

void HistogramPlot::setDistribution(const ImageOps::ChannelDistribution &distribution)
{
    m_distribution = distribution;
    m_maxCount = *std::max_element(m_distribution.bins.begin(), m_distribution.bins.end());
    update();
}

void HistogramPlot::setBarColor(QColor color)
{
    m_barColor = color;
    update();
}

void HistogramPlot::setThresholdsVisible(bool visible)
{
    m_thresholdsVisible = visible;
    update();
}

void HistogramPlot::setThresholdMin(int level)
{
    m_thresholds.min = std::clamp(level, 0, 255);
    update();
}

void HistogramPlot::setThresholdMax(int level)
{
    m_thresholds.max = std::clamp(level, 0, 255);
    update();
}

void HistogramPlot::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    const int bottom = height() - Origin;
    const auto xOf = [](int level) { return Origin + level; };

    p.fillRect(rect(), Qt::white);
    p.setPen(Qt::black);
    p.drawRect(rect().adjusted(0, 0, -1, -1));

    // Bars.
    const ImageOps::ChannelHistogram &bins = m_distribution.bins;
    p.setPen(m_barColor);
    for (int level = 0; level < 256; ++level) {
        if (bins[level] == 0)
            continue;
        const int h = static_cast<int>(qint64(bins[level]) * BarHeight / m_maxCount);
        p.drawLine(xOf(level), bottom - 1, xOf(level), bottom - 1 - h);
    }

    // Axes, ticks every 10 pixels and arrows.
    p.setPen(Qt::black);
    p.drawLine(Origin - 1, bottom, Origin + AxisLength, bottom);
    p.drawLine(Origin - 1, bottom, Origin - 1, bottom - BarHeight - 20);
    for (int x = Origin; x < Origin + AxisLength; x += 10)
        p.drawLine(x, bottom, x, bottom + 5);
    for (int y = Origin; y < BarHeight + 20; y += 10)
        p.drawLine(Origin, height() - y, Origin - 5, height() - y);
    const QPoint yTip(Origin - 1, bottom - BarHeight - 20);
    p.drawLine(yTip, yTip + QPoint(-3, 5));
    p.drawLine(yTip, yTip + QPoint(3, 5));
    p.drawText(yTip + QPoint(-6, -5), QStringLiteral("H"));
    const QPoint xTip(Origin + AxisLength, bottom);
    p.drawLine(xTip, xTip + QPoint(-5, 3));
    p.drawLine(xTip, xTip + QPoint(-5, -3));
    p.drawText(xTip + QPoint(5, 3), QStringLiteral("x"));

    // Signed channels (U, V, a*, b*): mark the zero.
    const auto [rangeMin, rangeMax] = m_distribution.range;
    if (rangeMin < 0 && rangeMax > 0) {
        const int zero = int(-rangeMin / (rangeMax - rangeMin) * 256);
        p.setPen(QPen(Qt::gray, 1, Qt::DashLine));
        p.drawLine(xOf(zero), bottom - 1, xOf(zero), bottom - BarHeight);
    }

    // Threshold range.
    if (m_thresholdsVisible) {
        const auto [thMin, thMax] = m_thresholds;
        p.setPen(Qt::darkGreen);
        p.drawLine(xOf(thMin), bottom - 1, xOf(thMin), bottom - 160);
        p.drawText(xOf(thMin), bottom - 162, QString::number(thMin));
        p.setPen(Qt::red);
        p.drawLine(xOf(thMax), bottom - 1, xOf(thMax), bottom - 160);
        p.drawText(xOf(thMax) + 3, bottom - 153, QString::number(thMax));

        const QBrush hatch(Qt::cyan, Qt::Dense6Pattern);
        const int top = bottom - BarHeight;
        if (thMin < thMax) {
            p.fillRect(xOf(thMin) + 1, top, thMax - thMin, BarHeight, hatch);
        } else {
            p.fillRect(xOf(thMin) + 1, top, 255 - thMin, BarHeight, hatch);
            p.fillRect(Origin + 1, top, thMax, BarHeight, hatch);
        }
    }

    // Statistics, in the unit of the channel. Levels are integers.
    p.setPen(Qt::black);
    const bool levels = rangeMin == 0 && rangeMax == 255;
    const auto number = [levels](double value) {
        return levels ? QString::number(qRound(value)) : QString::number(value, 'f', 1);
    };
    if (!levels) {
        p.drawText(StatsX, bottom - 140,
                   QStringLiteral("axis %1 to %2").arg(rangeMin).arg(rangeMax));
    }
    if (m_distribution.count == 0)
        return;
    p.drawText(StatsX, bottom - 120, QStringLiteral("min=%1").arg(number(m_distribution.min)));
    p.drawText(StatsX, bottom - 105, QStringLiteral("max=%1").arg(number(m_distribution.max)));
    p.drawText(StatsX, bottom - 90, QStringLiteral("mean=%1").arg(m_distribution.mean, 0, 'f', 3));
}

int HistogramPlot::levelAt(int x) const
{
    return std::clamp(x - Origin, 0, 255);
}

// Moves the threshold range so that its max is at maxLevel, keeping its width.
void HistogramPlot::shiftRangeTo(int maxLevel)
{
    const int newMin = maxLevel + (m_thresholds.min - m_thresholds.max);
    if (newMin >= 0 && newMin <= 255)
        m_thresholds = {newMin, maxLevel};
}

void HistogramPlot::mousePressEvent(QMouseEvent *event)
{
    if (!m_thresholdsVisible)
        return;
    const int level = levelAt(event->position().toPoint().x());
    if (event->button() == Qt::LeftButton) {
        m_draggingMax = std::abs(level - m_thresholds.max) <= std::abs(level - m_thresholds.min);
        (m_draggingMax ? m_thresholds.max : m_thresholds.min) = level;
    } else if (event->button() == Qt::RightButton) {
        shiftRangeTo(level);
    }
    update();
}

void HistogramPlot::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_thresholdsVisible)
        return;
    const int level = levelAt(event->position().toPoint().x());
    if (event->buttons() == Qt::LeftButton)
        (m_draggingMax ? m_thresholds.max : m_thresholds.min) = level;
    else if (event->buttons() == Qt::RightButton)
        shiftRangeTo(level);
    update();
}

void HistogramPlot::mouseReleaseEvent(QMouseEvent *)
{
    if (!m_thresholdsVisible)
        return;
    emit thresholdsChanged(m_thresholds);
}
