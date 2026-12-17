// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#include "ImageView.h"

#include "ImageDocument.h"
#include "ImageOps.h"

#include <QCursor>
#include <QFontDatabase>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollArea>
#include <QScrollBar>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>

namespace {

constexpr double MaximumZoom = 100.0;
constexpr double PixelValuesZoom = 35.0; // zoom from which pixel values are drawn
constexpr int MinimumDisplayedSize = 32; // pixels, at the minimum zoom
constexpr double WheelZoomStep = 0.001;  // per 1/8 degree of wheel rotation
constexpr double FastWheelZoomStep = 0.008;
constexpr int InfoLabelHeight = 22;

QString levelText(const QImage &image, QPoint pixel)
{
    if (ImageOps::isIndexed(image))
        return QStringLiteral("%1").arg(image.pixelIndex(pixel), 3);
    const QRgb rgb = image.pixel(pixel);
    return QStringLiteral("(%1,%2,%3)").arg(qRed(rgb), 3).arg(qGreen(rgb), 3).arg(qBlue(rgb), 3);
}

} // namespace

ImageView::ImageView(const ImageDocument *document, QScrollArea *scrollArea)
    : m_document(document)
    , m_scrollArea(scrollArea)
    , m_infoLabel(new QLabel(scrollArea->viewport()))
{
    setFocusPolicy(Qt::StrongFocus);

    m_infoLabel->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_infoLabel->setStyleSheet(QStringLiteral(
        "QLabel { background: black; color: white; border: 1px solid white; padding: 0 4px; }"));
    m_infoLabel->hide();

    connect(m_document, &ImageDocument::imageChanged, this, &ImageView::onImageChanged);
}

void ImageView::onImageChanged()
{
    updateCanvasSize();
    update();
}

void ImageView::setZoom(double zoom)
{
    zoom = std::clamp(zoom, minimumZoom(), MaximumZoom);
    if (zoom == m_zoom)
        return;

    // Keep the image point at the centre of the viewport in place.
    QScrollBar *hbar = m_scrollArea->horizontalScrollBar();
    QScrollBar *vbar = m_scrollArea->verticalScrollBar();
    const QPointF halfViewport =
        QPointF(m_scrollArea->viewport()->width(), m_scrollArea->viewport()->height()) / 2;
    const QPointF centre =
        (QPointF(hbar->value(), vbar->value()) + halfViewport - imageOffset()) / m_zoom;

    m_zoom = zoom;
    updateCanvasSize();

    const QPointF topLeft = centre * m_zoom + imageOffset() - halfViewport;
    hbar->setValue(qRound(topLeft.x()));
    vbar->setValue(qRound(topLeft.y()));
    update();
}

std::optional<QRect> ImageView::pendingCrop() const
{
    if (m_selection != Selection::AdjustableCrop)
        return std::nullopt;
    return selectionRect();
}

void ImageView::clearSelection()
{
    m_selection = Selection::None;
    m_infoLabel->hide();
    update();
}

double ImageView::minimumZoom() const
{
    // Zooming out stops when the image is MinimumDisplayedSize pixels wide.
    return std::min(1.0, double(MinimumDisplayedSize) / std::max(1, m_document->image().width()));
}

void ImageView::updateCanvasSize()
{
    const QSize scaled = (QSizeF(m_document->image().size()) * m_zoom).toSize();
    setMinimumSize(scaled);
    resize(scaled.expandedTo(m_scrollArea->viewport()->size()));
}

QPoint ImageView::imageOffset() const
{
    // The image is centred when it is smaller than the canvas.
    const QSizeF scaled = QSizeF(m_document->image().size()) * m_zoom;
    return {std::max(0, int(width() - scaled.width()) / 2),
            std::max(0, int(height() - scaled.height()) / 2)};
}

QPoint ImageView::pixelAt(QPointF widgetPos) const
{
    const QPointF p = (widgetPos - imageOffset()) / m_zoom;
    const QImage &image = m_document->image();
    return {std::clamp(int(std::floor(p.x())), 0, std::max(0, image.width() - 1)),
            std::clamp(int(std::floor(p.y())), 0, std::max(0, image.height() - 1))};
}

QRectF ImageView::pixelRect(QPoint pixel) const
{
    return {QPointF(imageOffset()) + QPointF(pixel) * m_zoom, QSizeF(m_zoom, m_zoom)};
}

QRect ImageView::selectionRect() const
{
    return QRect(m_selectionStart, m_selectionEnd).normalized();
}

void ImageView::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);
    painter.fillRect(event->rect(), Qt::black);

    const QImage &image = m_document->image();
    if (image.isNull())
        return;

    // Draw only the exposed part of the image, without smoothing.
    const QRectF target(imageOffset(), QSizeF(image.size()) * m_zoom);
    const QRectF exposed = QRectF(event->rect()) & target;
    const QRect source =
        QRectF((exposed.topLeft() - target.topLeft()) / m_zoom, exposed.size() / m_zoom)
            .toAlignedRect()
        & image.rect();
    if (source.isValid()) {
        painter.drawImage(QRectF(target.topLeft() + QPointF(source.topLeft()) * m_zoom,
                                 QSizeF(source.size()) * m_zoom),
                          image, source);
    }

    if (target.width() < width() || target.height() < height()) {
        painter.setPen(Qt::white);
        painter.drawRect(target.adjusted(-1, -1, 0, 0));
    }

    if (m_zoom >= PixelValuesZoom)
        paintPixelValues(painter, source);
    paintSelection(painter);
}

void ImageView::paintPixelValues(QPainter &painter, const QRect &exposed)
{
    const QImage &image = m_document->image();
    const bool indexed = ImageOps::isIndexed(image);

    // Size the text so that it fits in a pixel: one level or three lines R, G, B.
    QFont font = painter.font();
    font.setPixelSize(std::max(6, int(m_zoom / (indexed ? 3.0 : 4.5))));
    painter.setFont(font);

    for (int y = exposed.top(); y <= exposed.bottom(); ++y) {
        for (int x = exposed.left(); x <= exposed.right(); ++x) {
            const QRgb rgb = image.pixel(x, y);
            painter.setPen(QColor::fromRgb(rgb).value() < 140 ? Qt::white : Qt::black);
            const QString text = indexed ? QString::number(image.pixelIndex(x, y))
                                         : QStringLiteral("R:%1\nG:%2\nB:%3")
                                               .arg(qRed(rgb))
                                               .arg(qGreen(rgb))
                                               .arg(qBlue(rgb));
            painter.drawText(pixelRect({x, y}), Qt::AlignCenter, text);
        }
    }
}

void ImageView::paintSelection(QPainter &painter)
{
    switch (m_selection) {
    case Selection::None:
        return;
    case Selection::Profile:
        painter.setPen(Qt::red);
        painter.drawLine(pixelRect(m_selectionStart).center(), pixelRect(m_selectionEnd).center());
        return;
    case Selection::Crop:
    case Selection::AdjustableCrop: {
        painter.setPen(m_selection == Selection::Crop ? Qt::red : Qt::blue);
        const QRect rect = selectionRect();
        painter.drawRect(QRectF(pixelRect(rect.topLeft()).topLeft(),
                                pixelRect(rect.bottomRight()).bottomRight()));
        return;
    }
    }
}

void ImageView::wheelEvent(QWheelEvent *event)
{
    const double step =
        event->modifiers() & Qt::ControlModifier ? FastWheelZoomStep : WheelZoomStep;
    zoomBy(step * event->angleDelta().y());
    event->accept();
}

void ImageView::mousePressEvent(QMouseEvent *event)
{
    const QPoint pixel = pixelAt(event->position());
    const bool control = event->modifiers() & Qt::ControlModifier;

    switch (event->button()) {
    case Qt::LeftButton:
        if (control) {
            setCursor(Qt::CrossCursor);
            if (ImageOps::isIndexed(m_document->image()))
                emit colorIndexPicked(m_document->image().pixelIndex(pixel));
        } else {
            setCursor(Qt::ClosedHandCursor);
            m_panning = true;
            m_panStartGlobal = event->globalPosition().toPoint();
            m_panStartScroll = {m_scrollArea->horizontalScrollBar()->value(),
                                m_scrollArea->verticalScrollBar()->value()};
        }
        break;

    case Qt::MiddleButton:
        if (control)
            m_selection = Selection::Profile;
        else if (event->modifiers() & Qt::ShiftModifier)
            m_selection = Selection::AdjustableCrop;
        else
            m_selection = Selection::Crop;
        m_selectionStart = m_selectionEnd = pixel;
        setCursor(Qt::CrossCursor);
        showPixelInfo(pixel);
        update();
        break;

    case Qt::RightButton:
        setCursor(Qt::CrossCursor);
        showPixelInfo(pixel);
        break;

    default:
        break;
    }
}

void ImageView::mouseMoveEvent(QMouseEvent *event)
{
    const QPoint pixel = pixelAt(event->position());

    if (m_panning) {
        const QPoint delta = event->globalPosition().toPoint() - m_panStartGlobal;
        m_scrollArea->horizontalScrollBar()->setValue(m_panStartScroll.x() - delta.x());
        m_scrollArea->verticalScrollBar()->setValue(m_panStartScroll.y() - delta.y());
    } else if (event->buttons() == Qt::MiddleButton && m_selection != Selection::None) {
        m_selectionEnd = pixel;
        if (m_selection == Selection::Crop && (event->modifiers() & Qt::ShiftModifier))
            m_selection = Selection::AdjustableCrop;
        showPixelInfo(pixel);
        update();
    } else if (event->buttons() == Qt::RightButton) {
        showPixelInfo(pixel);
    }
}

void ImageView::mouseReleaseEvent(QMouseEvent *event)
{
    unsetCursor();
    if (event->button() == Qt::LeftButton)
        m_panning = false;
    if (event->button() == Qt::RightButton) {
        m_infoLabel->hide();
        return;
    }
    if (event->button() != Qt::MiddleButton)
        return;

    m_infoLabel->hide();
    const Selection selection = m_selection;
    const bool degenerate = m_selectionStart == m_selectionEnd;
    if (selection != Selection::AdjustableCrop || degenerate)
        m_selection = Selection::None;
    update();

    if (degenerate)
        return;
    if (selection == Selection::Profile)
        emit profileLineSelected(m_selectionStart, m_selectionEnd);
    else if (selection == Selection::Crop)
        emit cropRequested(selectionRect());
    else if (selection == Selection::AdjustableCrop)
        showSelectionInfo();
}

void ImageView::keyPressEvent(QKeyEvent *event)
{
    if (m_selection != Selection::AdjustableCrop) {
        QWidget::keyPressEvent(event); // let the viewer window handle it
        return;
    }

    switch (event->key()) {
    case Qt::Key_Up:
    case Qt::Key_Down:
    case Qt::Key_Left:
    case Qt::Key_Right:
        adjustCrop(event->key(), event->modifiers());
        break;
    case Qt::Key_Space: {
        const QRect rect = selectionRect();
        clearSelection();
        emit cropRequested(rect);
        break;
    }
    default:
        QWidget::keyPressEvent(event);
    }
}

// Arrows move the pending crop; with Shift, Up/Right enlarge it and
// Down/Left shrink it. Ctrl makes steps of 10 pixels.
void ImageView::adjustCrop(int key, Qt::KeyboardModifiers modifiers)
{
    const int step = modifiers & Qt::ControlModifier ? 10 : 1;
    const bool resize = modifiers & Qt::ShiftModifier;
    QPoint delta;
    switch (key) {
    case Qt::Key_Up:
        delta = resize ? QPoint(0, step) : QPoint(0, -step);
        break;
    case Qt::Key_Down:
        delta = resize ? QPoint(0, -step) : QPoint(0, step);
        break;
    case Qt::Key_Left:
        delta = {-step, 0};
        break;
    case Qt::Key_Right:
        delta = {step, 0};
        break;
    }

    const QRect bounds = m_document->image().rect();
    QRect rect = selectionRect();
    if (resize) {
        rect.adjust(-delta.x(), -delta.y(), delta.x(), delta.y());
        rect &= bounds;
        if (rect.isEmpty())
            return;
    } else {
        rect.translate(delta);
        rect.moveLeft(std::clamp(rect.left(), 0, std::max(0, bounds.width() - rect.width())));
        rect.moveTop(std::clamp(rect.top(), 0, std::max(0, bounds.height() - rect.height())));
    }
    m_selectionStart = rect.topLeft();
    m_selectionEnd = rect.bottomRight();
    showSelectionInfo();
    update();
}

void ImageView::showPixelInfo(QPoint pixel)
{
    const QImage &image = m_document->image();
    QString text;
    if (m_crop) {
        const QPoint original = pixel + m_crop->topLeft();
        text = QStringLiteral("x:%1 (%2) y:%3 (%4) ## %5")
                   .arg(original.x(), 4)
                   .arg(pixel.x(), 4)
                   .arg(original.y(), 4)
                   .arg(pixel.y(), 4)
                   .arg(levelText(image, pixel));
    } else {
        text = QStringLiteral("x:%1 y:%2 ## %3")
                   .arg(pixel.x(), 4)
                   .arg(pixel.y(), 4)
                   .arg(levelText(image, pixel));
        // Compare with the file, unless the image geometry changed since.
        const QImage &original = m_document->original();
        if (original.size() == image.size())
            text += QStringLiteral(" - %1").arg(levelText(original, pixel));
    }
    text += QStringLiteral(" ## zoom=%1").arg(m_zoom, 0, 'f', 2);
    showInfo(text);
}

void ImageView::showSelectionInfo()
{
    const QRect rect = selectionRect();
    showInfo(QStringLiteral("P1(%1,%2) - P2(%3,%4) - Size(%5,%6)")
                 .arg(rect.left(), 4)
                 .arg(rect.top(), 4)
                 .arg(rect.right(), 4)
                 .arg(rect.bottom(), 4)
                 .arg(rect.width())
                 .arg(rect.height()));
}

void ImageView::showInfo(const QString &text)
{
    // Stay at the top of the viewport, unless the mouse is there.
    QWidget *viewport = m_scrollArea->viewport();
    const bool mouseAtTop = viewport->mapFromGlobal(QCursor::pos()).y() < 2 * InfoLabelHeight;
    const int y = mouseAtTop ? viewport->height() - InfoLabelHeight - 2 : 2;
    m_infoLabel->setText(text);
    m_infoLabel->setGeometry(2, y, viewport->width() - 4, InfoLabelHeight);
    m_infoLabel->show();
    m_infoLabel->raise();
}
