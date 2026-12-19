// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#pragma once

#include <QPoint>
#include <QWidget>

#include <array>

class ImageDocument;
class QComboBox;
class QwtPlot;
class QwtPlotCurve;

// Plots the channels of the image along a segment (Ctrl + middle drag in the
// viewer): R, G and B by default, or those of YUV, Lab or HSV.
class ProfileWindow : public QWidget {
    Q_OBJECT

public:
    explicit ProfileWindow(const ImageDocument *document, QWidget *parent = nullptr);

    void setLine(QPoint from, QPoint to);

protected:
    void showEvent(QShowEvent *event) override;

private:
    void refresh();

    const ImageDocument *m_document;
    QComboBox *m_colorSpaceBox;
    QwtPlot *m_plot;
    std::array<QwtPlotCurve *, 3> m_curves;
    QPoint m_from;
    QPoint m_to;
};
