// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#include "HistogramWindow.h"

#include "ChannelNames.h"
#include "ColorTableWidget.h"
#include "HistogramPlot.h"
#include "ImageOps.h"

#include <QComboBox>
#include <QDial>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <algorithm>
#include <random>

namespace {

constexpr int ToolColumnWidth = 220;
constexpr int SmallDialWidth = 50;

QDial *createDial(int min, int max, int value)
{
    auto *dial = new QDial;
    dial->setRange(min, max);
    dial->setValue(value);
    return dial;
}

QString factorText(const QString &name, int dialValue)
{
    return QStringLiteral("%1 = %2").arg(name).arg(dialValue / 100.0, 0, 'f', 2);
}

QString channelText(QChar channel, int value)
{
    return QStringLiteral("%1 : %2").arg(channel).arg(value, 3);
}

QString thresholdText(const QString &name, int level)
{
    return QStringLiteral("%1 = %2").arg(name, level == ImageOps::KeepLevel
                                                   ? QStringLiteral("KEEP")
                                                   : QStringLiteral("%1").arg(level, 3));
}

} // namespace

HistogramWindow::HistogramWindow(ImageDocument *document, QWidget *parent)
    : QWidget(parent), m_document(document)
{
    setWindowTitle(tr("NxV - Histogram"));

    m_colorTable = new ColorTableWidget;
    m_redPlot = new HistogramPlot(Qt::red);
    m_greenPlot = new HistogramPlot(Qt::darkGreen);
    m_bluePlot = new HistogramPlot(Qt::blue);

    auto *toolColumn = new QWidget;
    toolColumn->setFixedWidth(ToolColumnWidth);
    auto *toolLayout = new QVBoxLayout(toolColumn);
    toolLayout->setContentsMargins(0, 0, 0, 0);
    toolLayout->addWidget(createColorTableGroup());
    toolLayout->addWidget(createRgbGroup());
    toolLayout->addWidget(createTransformGroup());
    toolLayout->addWidget(createThresholdGroup());
    toolLayout->addStretch();

    m_colorSpaceBox = new QComboBox;
    for (ImageOps::ColorSpace space : ChannelNames::ColorSpaces)
        m_colorSpaceBox->addItem(ChannelNames::name(space), QVariant::fromValue(space));
    m_colorSpaceBox->setToolTip(tr("Channels shown for colour images; gray images show their "
                                   "levels. Thresholding works on RGB only."));
    auto *spaceLayout = new QHBoxLayout;
    spaceLayout->addWidget(new QLabel(tr("Channels:")));
    spaceLayout->addWidget(m_colorSpaceBox);
    spaceLayout->addStretch();

    auto *histogramLayout = new QVBoxLayout;
    histogramLayout->addLayout(spaceLayout);
    m_plotGroups = {createHistogramGroup(m_redPlot), createHistogramGroup(m_greenPlot),
                    createHistogramGroup(m_bluePlot)};
    for (QGroupBox *group : m_plotGroups)
        histogramLayout->addWidget(group);

    auto *layout = new QHBoxLayout(this);
    layout->addWidget(toolColumn);
    layout->addLayout(histogramLayout, 1);

    connect(m_colorTable, &ColorTableWidget::colorSelected, this,
            &HistogramWindow::onColorSelected);
    for (HistogramPlot *plot : {m_redPlot, m_greenPlot, m_bluePlot}) {
        connect(plot, &HistogramPlot::thresholdsChanged, this,
                [this, plot] { onThresholdsChanged(plot); });
    }
    connect(m_document, &ImageDocument::imageReplaced, this, &HistogramWindow::onImageReplaced);
    connect(m_colorSpaceBox, &QComboBox::currentIndexChanged, this,
            &HistogramWindow::updateHistograms);
    updateHistograms();
}

QWidget *HistogramWindow::createColorTableGroup()
{
    auto *group = new QGroupBox(tr("Color Table"));
    auto *layout = new QVBoxLayout(group);
    layout->addWidget(m_colorTable, 0, Qt::AlignCenter);
    return group;
}

QWidget *HistogramWindow::createRgbGroup()
{
    m_redDial = createDial(0, 255, 0);
    m_greenDial = createDial(0, 255, 0);
    m_blueDial = createDial(0, 255, 0);
    m_redLabel = new QLabel(channelText(u'R', 0));
    m_greenLabel = new QLabel(channelText(u'G', 0));
    m_blueLabel = new QLabel(channelText(u'B', 0));

    auto *group = new QGroupBox(tr("RGB Color"));
    auto *layout = new QGridLayout(group);
    int column = 0;
    for (QDial *dial : {m_redDial, m_greenDial, m_blueDial}) {
        dial->setMaximumWidth(SmallDialWidth);
        layout->addWidget(dial, 0, column++);
        connect(dial, &QDial::valueChanged, this, &HistogramWindow::onRgbDialChanged);
    }
    layout->addWidget(m_redLabel, 1, 0);
    layout->addWidget(m_greenLabel, 1, 1);
    layout->addWidget(m_blueLabel, 1, 2);
    return group;
}

QWidget *HistogramWindow::createTransformGroup()
{
    auto *resetButton = new QPushButton(tr("Reset"));
    auto *shuffleGrayButton = new QPushButton(tr("Shuffle Gray"));
    auto *normalizeButton = new QPushButton(tr("Norm"));
    auto *shuffleColorButton = new QPushButton(tr("Shuffle RGB"));
    resetButton->setToolTip(tr("Restore the gray color table"));
    normalizeButton->setToolTip(tr("Stretch levels to [0, 255]"));

    // Dial values are factors x 100.
    m_gammaDial = createDial(1, 400, 100);
    m_gammaDial->setObjectName(QStringLiteral("gammaDial"));
    m_gammaLabel = new QLabel(factorText(tr("Gamma"), 100));
    m_saturationDial = createDial(0, 400, 100);
    m_saturationDial->setObjectName(QStringLiteral("saturationDial"));
    m_saturationLabel = new QLabel(factorText(tr("Sat."), 100)); // short: the dial is next to it
    m_saturationLabel->setToolTip(tr("Saturation"));
    m_saturationDial->setToolTip(tr("Saturation"));

    auto *group = new QGroupBox(tr("Color Transform"));
    auto *layout = new QGridLayout(group);
    layout->addWidget(resetButton, 0, 0);
    layout->addWidget(shuffleGrayButton, 0, 1);
    layout->addWidget(normalizeButton, 1, 0);
    layout->addWidget(shuffleColorButton, 1, 1);
    layout->addWidget(m_gammaLabel, 2, 0);
    layout->addWidget(m_gammaDial, 2, 1);
    layout->addWidget(m_saturationLabel, 3, 0);
    layout->addWidget(m_saturationDial, 3, 1);

    connect(resetButton, &QPushButton::clicked, this, [this] { setGrayColorTable(false); });
    connect(shuffleGrayButton, &QPushButton::clicked, this, [this] { setGrayColorTable(true); });
    connect(normalizeButton, &QPushButton::clicked, this, &HistogramWindow::normalize);
    connect(shuffleColorButton, &QPushButton::clicked, this, &HistogramWindow::setRandomColorTable);
    connect(m_gammaDial, &QDial::valueChanged, this, &HistogramWindow::onGammaChanged);
    connect(m_saturationDial, &QDial::valueChanged, this, &HistogramWindow::onSaturationChanged);
    return group;
}

QWidget *HistogramWindow::createThresholdGroup()
{
    m_insideDial = createDial(ImageOps::KeepLevel, 255, ImageOps::KeepLevel);
    m_outsideDial = createDial(ImageOps::KeepLevel, 255, 0);
    m_insideLabel = new QLabel(thresholdText(tr("In Selection"), ImageOps::KeepLevel));
    m_outsideLabel = new QLabel(thresholdText(tr("Out Selection"), 0));
    m_insideDial->setMaximumWidth(SmallDialWidth);
    m_outsideDial->setMaximumWidth(SmallDialWidth);
    auto *applyButton = new QPushButton(tr("Apply"));

    auto *group = new QGroupBox(tr("Histogram Threshold"));
    m_thresholdGroup = group;
    group->setToolTip(tr("Levels inside the histogram selection take the \"In\" value, the "
                         "others the \"Out\" value (KEEP leaves them unchanged)."));
    auto *layout = new QGridLayout(group);
    layout->addWidget(m_insideLabel, 0, 0);
    layout->addWidget(m_insideDial, 0, 1);
    layout->addWidget(m_outsideLabel, 1, 0);
    layout->addWidget(m_outsideDial, 1, 1);
    layout->addWidget(applyButton, 2, 0, 1, 2);

    connect(m_insideDial, &QDial::valueChanged, this,
            [this](int v) { m_insideLabel->setText(thresholdText(tr("In Selection"), v)); });
    connect(m_outsideDial, &QDial::valueChanged, this,
            [this](int v) { m_outsideLabel->setText(thresholdText(tr("Out Selection"), v)); });
    connect(applyButton, &QPushButton::clicked, this, &HistogramWindow::applyThreshold);
    return group;
}

QGroupBox *HistogramWindow::createHistogramGroup(HistogramPlot *plot)
{
    auto *group = new QGroupBox;
    auto *layout = new QVBoxLayout(group);
    layout->addWidget(plot);
    return group;
}

void HistogramWindow::selectColorIndex(int index)
{
    if (isVisible() && ImageOps::isIndexed(m_document->image()))
        m_colorTable->selectEntry(index);
}

void HistogramWindow::onImageReplaced(ImageDocument::ColorTablePolicy policy)
{
    QImage image = m_document->image();
    resetDials();

    if (!ImageOps::isIndexed(image)) {
        m_colorTable->setColorTable({});
    } else if (policy == ImageDocument::ColorTablePolicy::Keep
               && m_colorTable->colorTable().size() == image.colorCount()) {
        image.setColorTable(m_colorTable->colorTable());
        m_document->editImage(image);
    } else {
        m_colorTable->setColorTable(image.colorTable());
    }

    m_adjustSource = image;
    updateHistograms();
}

void HistogramWindow::onGammaChanged(int value)
{
    m_gammaLabel->setText(factorText(tr("Gamma"), value));
    applyAdjustments();
}

void HistogramWindow::onSaturationChanged(int value)
{
    m_saturationLabel->setText(factorText(tr("Sat."), value));
    applyAdjustments();
}

void HistogramWindow::applyAdjustments()
{
    QImage image = ImageOps::gammaCorrected(m_adjustSource, m_gammaDial->value() / 100.0);
    if (ImageOps::isIndexed(image)) // gray levels have no saturation
        image.setColorTable(m_document->image().colorTable()); // may have been edited since
    else
        image = ImageOps::saturationAdjusted(image, m_saturationDial->value() / 100.0);
    publish(image);
}

void HistogramWindow::onRgbDialChanged()
{
    m_redLabel->setText(channelText(u'R', m_redDial->value()));
    m_greenLabel->setText(channelText(u'G', m_greenDial->value()));
    m_blueLabel->setText(channelText(u'B', m_blueDial->value()));
    m_colorTable->setSelectedColor(m_redDial->value(), m_greenDial->value(), m_blueDial->value());
    commitColorTable();
}

void HistogramWindow::onColorSelected(QRgb color)
{
    {
        const QSignalBlocker blockRed(m_redDial);
        const QSignalBlocker blockGreen(m_greenDial);
        const QSignalBlocker blockBlue(m_blueDial);
        m_redDial->setValue(qRed(color));
        m_greenDial->setValue(qGreen(color));
        m_blueDial->setValue(qBlue(color));
    }
    onRgbDialChanged();
}

void HistogramWindow::onThresholdsChanged(HistogramPlot *source)
{
    // The three channels of an indexed image are the same: keep them in sync.
    if (!ImageOps::isIndexed(m_document->image()))
        return;
    const ImageOps::LevelRange range = source->thresholds();
    for (HistogramPlot *plot : {m_redPlot, m_greenPlot, m_bluePlot}) {
        plot->setThresholdMin(range.min);
        plot->setThresholdMax(range.max);
    }
}

void HistogramWindow::normalize()
{
    QImage image = m_document->image();
    ImageOps::normalize(image);
    m_colorTable->setColorTable(image.colorTable());
    commit(image);
}

void HistogramWindow::setGrayColorTable(bool shuffled)
{
    QImage image = m_document->image();
    if (!ImageOps::isIndexed(image))
        return;

    QList<QRgb> table = ImageOps::grayColorTable();
    table.resize(image.colorCount());
    if (shuffled)
        std::shuffle(table.begin(), table.end(), std::mt19937(std::random_device{}()));
    m_colorTable->setColorTable(table);
    image.setColorTable(table);
    commit(image);
}

void HistogramWindow::setRandomColorTable()
{
    QImage image = m_document->image();
    if (!ImageOps::isIndexed(image))
        return;

    QList<QRgb> table = image.colorTable();
    auto *random = QRandomGenerator::global();
    for (QRgb &color : table) {
        color =
            qRgba(random->bounded(256), random->bounded(256), random->bounded(256), qAlpha(color));
    }
    m_colorTable->setColorTable(table);
    image.setColorTable(table);
    commit(image);
}

void HistogramWindow::applyThreshold()
{
    QImage image = m_document->image();
    ImageOps::applyThreshold(
        image, m_insideDial->value(), m_outsideDial->value(),
        {m_redPlot->thresholds(), m_greenPlot->thresholds(), m_bluePlot->thresholds()});
    commit(image);
}

void HistogramWindow::commit(const QImage &image)
{
    // The image includes the gamma and saturation: it is the new source, and
    // the dials start again from it.
    m_adjustSource = image;
    resetDials();
    publish(image);
}

void HistogramWindow::publish(const QImage &image)
{
    m_document->editImage(image);
    updateHistograms();
}

void HistogramWindow::commitColorTable()
{
    QImage image = m_document->image();
    if (!ImageOps::isIndexed(image))
        return;
    image.setColorTable(m_colorTable->colorTable());
    m_document->editImage(image);
}

void HistogramWindow::updateHistograms()
{
    const QImage &image = m_document->image();
    const bool indexed = ImageOps::isIndexed(image);
    const auto space = indexed ? ImageOps::ColorSpace::RGB
                               : m_colorSpaceBox->currentData().value<ImageOps::ColorSpace>();
    const bool rgb = space == ImageOps::ColorSpace::RGB;
    m_colorSpaceBox->setEnabled(!indexed);
    m_thresholdGroup->setEnabled(rgb);

    const auto distributions = ImageOps::distributions(image, space);
    const auto channels = ImageOps::channels(space);
    const std::array<HistogramPlot *, 3> plots = {m_redPlot, m_greenPlot, m_bluePlot};
    const std::array<QString, 3> rgbTitles = {tr("Red Channel"), tr("Green Channel"),
                                              tr("Blue Channel")};
    for (int k = 0; k < 3; ++k) {
        plots[k]->setDistribution(distributions[k]);
        plots[k]->setBarColor(ChannelNames::plotColor(channels[k]));
        plots[k]->setThresholdsVisible(rgb);
        m_plotGroups[k]->setTitle(rgb ? rgbTitles[k] : ChannelNames::name(channels[k]));
        m_plotGroups[k]->setToolTip(ChannelNames::description(channels[k]));
    }
    m_colorTable->setUsedEntries(indexed ? distributions[0].bins : ImageOps::ChannelHistogram{});
}

void HistogramWindow::resetDials()
{
    const QSignalBlocker blockGamma(m_gammaDial);
    const QSignalBlocker blockSaturation(m_saturationDial);
    m_gammaDial->setValue(100);
    m_saturationDial->setValue(100);
    m_gammaLabel->setText(factorText(tr("Gamma"), 100));
    m_saturationLabel->setText(factorText(tr("Sat."), 100));
}
