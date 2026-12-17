// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#pragma once

#include <QList>
#include <QWidget>

#include <array>

// Shows a 256-entry colour table as a 16x16 grid. Only the entries used by
// the image are drawn.
//
// Left click/drag selects entries (they all take the colour of the first
// selected one); right click clears the selection.
class ColorTableWidget : public QWidget {
    Q_OBJECT

public:
    explicit ColorTableWidget(QWidget *parent = nullptr);

    QList<QRgb> colorTable() const { return m_table; }
    // Replaces the table and clears the selection.
    void setColorTable(const QList<QRgb> &table);

    // Marks which entries are used by the image (non-zero histogram count).
    void setUsedEntries(const std::array<int, 256> &histogram);

    // Gives the colour (r, g, b) to every selected entry.
    void setSelectedColor(int r, int g, int b);

    // Adds an entry to the selection.
    void selectEntry(int index);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

signals:
    // Emitted when an entry is selected, with the colour it now has.
    void colorSelected(QRgb color);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    bool event(QEvent *event) override;

private:
    // The table index under a widget position, or -1.
    int entryAt(QPoint pos) const;
    bool isSelectable(int index) const;

    QList<QRgb> m_table;
    std::array<bool, 256> m_used{};
    QList<int> m_selection;
};
