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
        return tr("H (HSV, HSL)");
    case Channel::Saturation:
        return tr("S (HSV)");
    case Channel::Value:
        return tr("V (HSV)");
    case Channel::HslSaturation:
        return tr("S (HSL)");
    case Channel::HslLightness:
        return tr("L (HSL)");
    case Channel::Chroma:
        return tr("C* (LCh)");
    case Channel::LabHue:
        return tr("h (LCh)");
    case Channel::CieX:
        return tr("X (XYZ)");
    case Channel::CieY:
        return tr("Y (XYZ)");
    case Channel::CieZ:
        return tr("Z (XYZ)");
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
    case Channel::HslSaturation:
        return tr("HSL saturation, 0 to 255");
    case Channel::HslLightness:
        return tr("HSL lightness: (max(R, G, B) + min(R, G, B)) / 2");
    case Channel::Chroma:
        return tr("CIE LCh chroma: distance from gray, sqrt(a*^2 + b*^2)");
    case Channel::LabHue:
        return tr("CIE LCh hue angle in degrees, from a* and b*; circular");
    case Channel::CieX:
        return tr("CIE XYZ X (D65), 0 to 95");
    case Channel::CieY:
        return tr("CIE XYZ Y: relative luminance (D65), 0 to 100");
    case Channel::CieZ:
        return tr("CIE XYZ Z (D65), 0 to 109");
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
    case Channel::CieX:
        return Qt::red;
    case Channel::Green:
    case Channel::CieY:
        return Qt::darkGreen;
    case Channel::Blue:
    case Channel::ChromaU:
    case Channel::LabB:
    case Channel::CieZ:
        return Qt::blue;
    case Channel::Hue:
    case Channel::LabHue:
        return Qt::darkMagenta;
    case Channel::Saturation:
    case Channel::HslSaturation:
    case Channel::Chroma:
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
    case ColorSpace::LCh:
        return tr("CIE LCh");
    case ColorSpace::HSV:
        return tr("HSV");
    case ColorSpace::HSL:
        return tr("HSL");
    case ColorSpace::XYZ:
        return tr("CIE XYZ");
    }
    return {};
}

} // namespace ChannelNames
