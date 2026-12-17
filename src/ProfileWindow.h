// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#pragma once

#include <QPoint>
#include <qwt_plot.h>

class ImageDocument;
class QwtPlotCurve;

// Plots the R, G and B levels of the image along a segment (Ctrl + middle
// drag in the viewer).
class ProfileWindow : public QwtPlot {
    Q_OBJECT

public:
    explicit ProfileWindow(const ImageDocument *document, QWidget *parent = nullptr);

    void setLine(QPoint from, QPoint to);

protected:
    void showEvent(QShowEvent *event) override;

private:
    void refresh();

    const ImageDocument *m_document;
    QwtPlotCurve *m_redCurve;
    QwtPlotCurve *m_greenCurve;
    QwtPlotCurve *m_blueCurve;
    QPoint m_from;
    QPoint m_to;
};
