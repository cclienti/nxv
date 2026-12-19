// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#pragma once

#include <QImage>
#include <QObject>

// The image shared by every NxV window.
//
// The viewer replaces it (loading, crop, flip...) and the histogram window
// edits it (gamma, colour table...). Every other window only observes it.
class ImageDocument : public QObject {
    Q_OBJECT

public:
    // What the histogram window does with its colour table when the image is
    // replaced: take the one of the new image, or apply the current one to the
    // new image (to compare a series of images with the same false colours).
    enum class ColorTablePolicy { Reset, Keep };
    Q_ENUM(ColorTablePolicy)

    using QObject::QObject;

    // The image as displayed.
    const QImage &image() const { return m_image; }

    // The image as read from its file, before any edit or crop.
    const QImage &original() const { return m_original; }

    void setOriginal(const QImage &original) { m_original = original; }

    // Replaces the displayed image. Emits imageReplaced() then imageChanged().
    void replaceImage(const QImage &image, ColorTablePolicy policy = ColorTablePolicy::Reset);

    // Updates the pixels or colour table of the displayed image from an
    // editing tool. Emits imageEdited() then imageChanged().
    void editImage(const QImage &image);

signals:
    void imageReplaced(ImageDocument::ColorTablePolicy policy);
    void imageEdited();
    void imageChanged();

private:
    QImage m_image;
    QImage m_original;
};
