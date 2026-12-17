// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#include "ColorTableWidget.h"

#include <QHelpEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QToolTip>

namespace {

constexpr int Columns = 16;
constexpr int CellPitch = 12; // cell size including the gap
constexpr int CellSize = 10;

QRect cellRect(int index)
{
    return {(index % Columns) * CellPitch, (index / Columns) * CellPitch, CellSize, CellSize};
}

} // namespace

ColorTableWidget::ColorTableWidget(QWidget *parent) : QWidget(parent)
{
}

QSize ColorTableWidget::sizeHint() const
{
    return {Columns * CellPitch, Columns * CellPitch};
}

void ColorTableWidget::setColorTable(const QList<QRgb> &table)
{
    m_table = table;
    m_selection.clear();
    update();
}

void ColorTableWidget::setUsedEntries(const std::array<int, 256> &histogram)
{
    for (int i = 0; i < 256; ++i)
        m_used[i] = histogram[i] != 0;
    update();
}

void ColorTableWidget::setSelectedColor(int r, int g, int b)
{
    for (int index : std::as_const(m_selection))
        m_table[index] = qRgb(r, g, b);
    update();
}

void ColorTableWidget::selectEntry(int index)
{
    if (index < 0 || index >= m_table.size())
        return;
    m_selection.append(index);
    if (m_selection.size() > 1) {
        const QRgb first = m_table[m_selection.first()];
        setSelectedColor(qRed(first), qGreen(first), qBlue(first));
    }
    update();
    emit colorSelected(m_table[index]);
}

int ColorTableWidget::entryAt(QPoint pos) const
{
    if (pos.x() < 0 || pos.y() < 0 || pos.x() >= Columns * CellPitch
        || pos.y() >= Columns * CellPitch)
        return -1;
    const int index = pos.x() / CellPitch + (pos.y() / CellPitch) * Columns;
    return index < m_table.size() ? index : -1;
}

bool ColorTableWidget::isSelectable(int index) const
{
    return index >= 0 && m_used[index] && !m_selection.contains(index);
}

void ColorTableWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(QRect(QPoint(0, 0), sizeHint()), Qt::black);

    p.setPen(Qt::white);
    for (int i = 0; i < m_table.size(); ++i) {
        if (!m_used[i])
            continue;
        p.fillRect(cellRect(i), QColor::fromRgb(m_table[i]));
        p.drawRect(cellRect(i));
    }

    p.setPen(Qt::blue);
    for (int index : std::as_const(m_selection))
        p.drawRect(cellRect(index));
}

void ColorTableWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        const int index = entryAt(event->position().toPoint());
        if (isSelectable(index))
            selectEntry(index);
    } else if (event->button() == Qt::RightButton) {
        m_selection.clear();
        update();
    }
}

void ColorTableWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (event->buttons() != Qt::LeftButton)
        return;
    const int index = entryAt(event->position().toPoint());
    if (isSelectable(index))
        selectEntry(index);
}

bool ColorTableWidget::event(QEvent *event)
{
    if (event->type() == QEvent::ToolTip) {
        auto *helpEvent = static_cast<QHelpEvent *>(event);
        const int index = entryAt(helpEvent->pos());
        if (index >= 0 && m_used[index])
            QToolTip::showText(helpEvent->globalPos(), QString::number(index));
        else
            QToolTip::hideText();
        return true;
    }
    return QWidget::event(event);
}
