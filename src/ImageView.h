// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#pragma once

#include <QPoint>
#include <QRect>
#include <QWidget>

#include <optional>

class ImageDocument;
class QLabel;
class QScrollArea;

// The canvas of the viewer window: draws the zoomed image and handles the
// mouse.
//
//  - left drag: pan;               Ctrl + left click: pick a colour table entry
//  - middle drag: crop;            Shift + middle drag: adjustable crop
//  - Ctrl + middle drag: profile;  right button: pixel information
//  - wheel: zoom (faster with Ctrl)
//
// While an adjustable crop is pending, the arrow keys move it (resize it with
// Shift, by 10 pixels with Ctrl) and Space applies it.
class ImageView : public QWidget {
    Q_OBJECT

public:
    ImageView(const ImageDocument *document, QScrollArea *scrollArea);

    double zoom() const { return m_zoom; }
    // Sets the zoom factor, keeping the centre of the view in place.
    void setZoom(double zoom);
    void zoomBy(double delta) { setZoom(m_zoom + delta); }

    // The crop applied to the displayed image, in original image coordinates.
    // Used to show original coordinates in the pixel information.
    void setCrop(std::optional<QRect> crop) { m_crop = crop; }

    // The adjustable crop waiting to be applied, if any.
    std::optional<QRect> pendingCrop() const;

    // Removes the selection and the pixel information.
    void clearSelection();

signals:
    void cropRequested(QRect rect);
    void profileLineSelected(QPoint from, QPoint to);
    void colorIndexPicked(int index);

protected:
    void paintEvent(QPaintEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    enum class Selection { None, Crop, AdjustableCrop, Profile };

    void onImageChanged();
    void updateCanvasSize();
    double minimumZoom() const;
    QPoint imageOffset() const;
    // The image pixel under a widget position, clamped to the image.
    QPoint pixelAt(QPointF widgetPos) const;
    QRectF pixelRect(QPoint pixel) const;
    QRect selectionRect() const;

    void paintPixelValues(QPainter &painter, const QRect &exposed);
    void paintSelection(QPainter &painter);

    void showPixelInfo(QPoint pixel);
    void showSelectionInfo();
    void showInfo(const QString &text);
    void adjustCrop(int key, Qt::KeyboardModifiers modifiers);

    const ImageDocument *m_document;
    QScrollArea *m_scrollArea;
    QLabel *m_infoLabel;

    double m_zoom = 1.0;
    std::optional<QRect> m_crop;

    bool m_panning = false;
    QPoint m_panStartGlobal;
    QPoint m_panStartScroll;

    Selection m_selection = Selection::None;
    QPoint m_selectionStart;
    QPoint m_selectionEnd;
};
