// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#include "HistogramPlot.h"

#include <QMouseEvent>
#include <QPainter>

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

void HistogramPlot::setHistogram(const ImageOps::ChannelHistogram &histogram)
{
    m_histogram = histogram;
    m_maxCount = *std::max_element(m_histogram.begin(), m_histogram.end());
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
    p.setPen(m_barColor);
    for (int level = 0; level < 256; ++level) {
        if (m_histogram[level] == 0)
            continue;
        const int h = static_cast<int>(qint64(m_histogram[level]) * BarHeight / m_maxCount);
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

    // Threshold range.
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

    // Statistics.
    const auto first =
        std::find_if(m_histogram.begin(), m_histogram.end(), [](int count) { return count > 0; });
    if (first == m_histogram.end())
        return;
    const auto last =
        std::find_if(m_histogram.rbegin(), m_histogram.rend(), [](int count) { return count > 0; });
    qint64 pixels = 0, sum = 0;
    for (int level = 0; level < 256; ++level) {
        pixels += m_histogram[level];
        sum += qint64(m_histogram[level]) * level;
    }
    p.setPen(Qt::black);
    p.drawText(StatsX, bottom - 120, QStringLiteral("min=%1").arg(first - m_histogram.begin()));
    p.drawText(StatsX, bottom - 105,
               QStringLiteral("max=%1").arg(255 - (last - m_histogram.rbegin())));
    p.drawText(StatsX, bottom - 90,
               QStringLiteral("mean=%1").arg(double(sum) / double(pixels), 0, 'f', 3));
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
    const int level = levelAt(event->position().toPoint().x());
    if (event->buttons() == Qt::LeftButton)
        (m_draggingMax ? m_thresholds.max : m_thresholds.min) = level;
    else if (event->buttons() == Qt::RightButton)
        shiftRangeTo(level);
    update();
}

void HistogramPlot::mouseReleaseEvent(QMouseEvent *)
{
    emit thresholdsChanged(m_thresholds);
}
