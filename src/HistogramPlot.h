// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#pragma once

#include "ImageOps.h"

#include <QWidget>

// Draws the histogram of one channel (256 bins over the channel range) with a
// [min, max] threshold range on the bins.
//
// Left-drag moves the threshold bound under the mouse; right-drag moves the
// whole range. The thresholds can be hidden, e.g. for channels the threshold
// tool does not work on.
class HistogramPlot : public QWidget {
    Q_OBJECT

public:
    explicit HistogramPlot(QColor barColor, QWidget *parent = nullptr);

    void setDistribution(const ImageOps::ChannelDistribution &distribution);
    void setBarColor(QColor color);

    void setThresholdsVisible(bool visible);

    ImageOps::LevelRange thresholds() const { return m_thresholds; }
    void setThresholdMin(int level);
    void setThresholdMax(int level);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

signals:
    // Emitted when the user releases the mouse after moving a threshold.
    void thresholdsChanged(ImageOps::LevelRange thresholds);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    int levelAt(int x) const;
    void shiftRangeTo(int maxLevel);

    QColor m_barColor;
    ImageOps::ChannelDistribution m_distribution;
    int m_maxCount = 0;
    ImageOps::LevelRange m_thresholds;
    bool m_draggingMax = true;
    bool m_thresholdsVisible = true;
};
