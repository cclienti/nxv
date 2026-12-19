// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#pragma once

#include "ImageOps.h"

#include <QColor>
#include <QString>

// User-visible names of the colour channels and spaces, shared by the
// histogram, profile and 3D windows.
namespace ChannelNames {

// Short name, e.g. "Y (luma)" or "a* (Lab)".
QString name(ImageOps::Channel channel);

// One-line definition, for tooltips (empty for R, G, B).
QString description(ImageOps::Channel channel);

// Colour used to draw the channel in plots.
QColor plotColor(ImageOps::Channel channel);

// e.g. "RGB", "YUV".
QString name(ImageOps::ColorSpace space);

// The colour space lists, in display order.
inline constexpr ImageOps::ColorSpace ColorSpaces[] = {
    ImageOps::ColorSpace::RGB, ImageOps::ColorSpace::YUV, ImageOps::ColorSpace::Lab,
    ImageOps::ColorSpace::LCh, ImageOps::ColorSpace::HSV, ImageOps::ColorSpace::HSL,
    ImageOps::ColorSpace::XYZ};

} // namespace ChannelNames
