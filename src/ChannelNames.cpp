// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#include "ChannelNames.h"

#include <QCoreApplication>

namespace ChannelNames {

namespace {

QString tr(const char *text)
{
    return QCoreApplication::translate("ChannelNames", text);
}

} // namespace

using ImageOps::Channel;
using ImageOps::ColorSpace;

QString name(Channel channel)
{
    switch (channel) {
    case Channel::Mean:
        return tr("Mean RGB");
    case Channel::Red:
        return tr("R");
    case Channel::Green:
        return tr("G");
    case Channel::Blue:
        return tr("B");
    case Channel::Luma:
        return tr("Y (luma)");
    case Channel::ChromaU:
        return tr("U");
    case Channel::ChromaV:
        return tr("V");
    case Channel::Lightness:
        return tr("L* (Lab)");
    case Channel::LabA:
        return tr("a* (Lab)");
    case Channel::LabB:
        return tr("b* (Lab)");
    case Channel::Hue:
        return tr("H (HSV)");
    case Channel::Saturation:
        return tr("S (HSV)");
    case Channel::Value:
        return tr("V (HSV)");
    }
    return {};
}

QString description(Channel channel)
{
    switch (channel) {
    case Channel::Mean:
        return tr("(R + G + B) / 3");
    case Channel::Luma:
        return tr("YUV luma, BT.601: 0.299 R + 0.587 G + 0.114 B");
    case Channel::ChromaU:
        return tr("YUV blue chroma (Cb - 128)");
    case Channel::ChromaV:
        return tr("YUV red chroma (Cr - 128)");
    case Channel::Lightness:
        return tr("CIE Lab lightness, 0 to 100");
    case Channel::LabA:
        return tr("CIE Lab green (-) to red (+)");
    case Channel::LabB:
        return tr("CIE Lab blue (-) to yellow (+)");
    case Channel::Hue:
        return tr("Hue in degrees; circular: red is both 0 and 360");
    case Channel::Saturation:
        return tr("Saturation, 0 to 255");
    case Channel::Value:
        return tr("Value: max(R, G, B)");
    default:
        return {};
    }
}

QColor plotColor(Channel channel)
{
    switch (channel) {
    case Channel::Red:
    case Channel::ChromaV:
    case Channel::LabA:
        return Qt::red;
    case Channel::Green:
        return Qt::darkGreen;
    case Channel::Blue:
    case Channel::ChromaU:
    case Channel::LabB:
        return Qt::blue;
    case Channel::Hue:
        return Qt::darkMagenta;
    case Channel::Saturation:
        return Qt::darkCyan;
    default:
        return Qt::black;
    }
}

QString name(ColorSpace space)
{
    switch (space) {
    case ColorSpace::RGB:
        return tr("RGB");
    case ColorSpace::YUV:
        return tr("YUV");
    case ColorSpace::Lab:
        return tr("CIE Lab");
    case ColorSpace::HSV:
        return tr("HSV");
    }
    return {};
}

} // namespace ChannelNames
