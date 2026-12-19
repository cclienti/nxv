// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#include "ImageDocument.h"

void ImageDocument::replaceImage(const QImage &image, ColorTablePolicy policy)
{
    m_image = image;
    emit imageReplaced(policy);
    emit imageChanged();
}

void ImageDocument::editImage(const QImage &image)
{
    m_image = image;
    emit imageEdited();
    emit imageChanged();
}
