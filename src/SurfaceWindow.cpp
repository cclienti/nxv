// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#include "SurfaceWindow.h"

#include "ChannelNames.h"
#include "ImageDocument.h"
#include "ImageOps.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QImage>
#include <QImageWriter>
#include <QLabel>
#include <QLinearGradient>
#include <QMessageBox>
#include <QQuickWidget>
#include <QSlider>
#include <QtGraphs/QGraphsTheme>
#include <QtGraphs/QSurface3DSeries>
#include <QtGraphs/QSurfaceDataProxy>
#include <QtGraphs/QValue3DAxis>
#include <QtGraphsWidgets/Q3DSurfaceWidgetItem>
#include <QVBoxLayout>

namespace {

// The choices of the "Height" list, in display order.
constexpr ImageOps::Channel HeightChannels[] = {
    ImageOps::Channel::Luma,  ImageOps::Channel::ChromaU,   ImageOps::Channel::ChromaV,
    ImageOps::Channel::Red,   ImageOps::Channel::Green,     ImageOps::Channel::Blue,
    ImageOps::Channel::Mean,  ImageOps::Channel::Lightness, ImageOps::Channel::LabA,
    ImageOps::Channel::LabB,  ImageOps::Channel::Chroma,    ImageOps::Channel::LabHue,
    ImageOps::Channel::Hue,   ImageOps::Channel::Saturation, ImageOps::Channel::Value,
    ImageOps::Channel::HslSaturation, ImageOps::Channel::HslLightness,
    ImageOps::Channel::CieX,  ImageOps::Channel::CieY,      ImageOps::Channel::CieZ,
};

// Sample positions 0, step, 2 step... and always the last pixel.
QList<int> samples(int size, int step)
{
    QList<int> positions;
    for (int p = 0; p < size; p += step)
        positions << p;
    if (positions.last() != size - 1)
        positions << size - 1;
    return positions;
}

QValue3DAxis *createAxis(const QString &title)
{
    auto *axis = new QValue3DAxis;
    axis->setTitle(title);
    axis->setTitleVisible(true);
    axis->setLabelFormat(QStringLiteral("%d"));
    axis->setLabelSize(1.8);        // with the bigger theme font: see the constructor
    axis->setLabelAutoAngle(30.0f); // turn labels towards the camera
    return axis;
}

} // namespace

SurfaceWindow::SurfaceWindow(const ImageDocument *document, QWidget *parent)
    : QWidget(parent)
    , m_document(document)
    , m_quickWidget(new QQuickWidget)
    , m_graph(new Q3DSurfaceWidgetItem(this))
    , m_series(new QSurface3DSeries)
    , m_channelBox(new QComboBox)
    , m_meshCheckBox(new QCheckBox(tr("Mesh")))
    , m_stepSlider(new QSlider(Qt::Vertical))
    , m_readout(new QLabel)
{
    setWindowTitle(tr("NxV - 3D View"));
    resize(1000, 800);

    m_stepSlider->setRange(1, 32);
    m_stepSlider->setValue(4);
    m_stepSlider->setToolTip(tr("Sampling step, in pixels"));

    for (ImageOps::Channel channel : HeightChannels) {
        m_channelBox->addItem(ChannelNames::name(channel), QVariant::fromValue(channel));
        m_channelBox->setItemData(m_channelBox->count() - 1, ChannelNames::description(channel),
                                  Qt::ToolTipRole);
    }
    m_channelBox->setToolTip(tr("Height of the surface for colour images; gray images use "
                                "their levels"));

    auto *controls = new QVBoxLayout;
    controls->addWidget(new QLabel(tr("Height:")));
    controls->addWidget(m_channelBox);
    controls->addWidget(m_meshCheckBox);
    controls->addWidget(m_stepSlider, 1, Qt::AlignHCenter);
    controls->addWidget(m_readout);
    auto *layout = new QHBoxLayout(this);
    layout->addWidget(m_quickWidget, 1);
    layout->addLayout(controls);

    m_quickWidget->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_graph->setWidget(m_quickWidget);
    m_graph->activeTheme()->setColorScheme(QGraphsTheme::ColorScheme::Light);
    // Qt Graphs sets no gap between an axis title and its tick labels: without
    // their boxes, the texts no longer touch.
    m_graph->activeTheme()->setLabelBackgroundVisible(false);
    m_graph->activeTheme()->setLabelBorderVisible(false);
    // A bigger font gives bigger, sharper labels: Qt Graphs draws each one
    // into a texture of the font's size.
    QFont labelFont = m_graph->activeTheme()->labelFont();
    labelFont.setPointSizeF(labelFont.pointSizeF() * 1.5);
    labelFont.setStyleStrategy(QFont::PreferAntialias);
    m_graph->activeTheme()->setLabelFont(labelFont);
    m_graph->setMsaaSamples(4); // smooth the edges of the scene and of the labels
    // A thin, light grid: Qt Graphs has no dotted lines.
    QGraphsLine grid = m_graph->activeTheme()->grid();
    grid.setMainColor(QColor(0xc0, 0xc0, 0xc0));
    grid.setMainWidth(1.0);
    m_graph->activeTheme()->setGrid(grid);
    // Rotate with the left button, pan with the right one, zoom with the wheel.
    m_graph->setDragButton(Qt::LeftButton);
    m_graph->setPanEnabled(true);
    m_graph->setPanButton(Qt::RightButton);

    // x and y are the image axes; the height is a level or a colour channel.
    m_graph->setAxisX(createAxis(QStringLiteral("x")));
    m_graph->setAxisY(createAxis(tr("level")));
    m_graph->setAxisZ(createAxis(QStringLiteral("y")));
    m_graph->axisZ()->setReversed(true); // image rows go down

    QLinearGradient gradient;
    gradient.setColorAt(0.0, Qt::blue);
    gradient.setColorAt(1.0, Qt::red);
    m_series->setBaseGradient(gradient);
    m_series->setColorStyle(QGraphsTheme::ColorStyle::RangeGradient);
    m_series->setItemLabelFormat(QStringLiteral("(@xLabel, @zLabel): @yLabel"));
    // The readout of the selected point is hard to read over the surface: the
    // panel shows it instead.
    m_series->setItemLabelVisible(false);
    connect(m_series, &QSurface3DSeries::itemLabelChanged, m_readout, &QLabel::setText);
    m_graph->addSeries(m_series);
    updateDrawMode();
    resetView();

    connect(m_stepSlider, &QSlider::valueChanged, this, &SurfaceWindow::refresh);
    connect(m_channelBox, &QComboBox::currentIndexChanged, this, &SurfaceWindow::refresh);
    connect(m_meshCheckBox, &QCheckBox::toggled, this, &SurfaceWindow::updateDrawMode);
    connect(m_document, &ImageDocument::imageChanged, this, [this] {
        if (isVisible())
            refresh();
    });
}

void SurfaceWindow::exportView()
{
    if (!isVisible())
        return;

    QStringList patterns;
    for (const QByteArray &format : QImageWriter::supportedImageFormats())
        patterns << QStringLiteral("*.") + QString::fromLatin1(format);
    QFileDialog dialog(this, tr("Export 3D View"), m_exportPath,
                       tr("Images (%1)").arg(patterns.join(u' ')));
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setDefaultSuffix(QStringLiteral("png"));
    if (dialog.exec() != QDialog::Accepted || dialog.selectedFiles().isEmpty())
        return;

    m_exportPath = dialog.selectedFiles().constFirst();
    if (!m_quickWidget->grabFramebuffer().save(m_exportPath))
        QMessageBox::warning(this, windowTitle(), tr("Could not save %1.").arg(m_exportPath));
}

void SurfaceWindow::resetView()
{
    m_graph->setCameraPreset(QtGraphs3D::CameraPreset::IsometricRightHigh);
    m_graph->setCameraTargetPosition({0, 0, 0});
    m_graph->setCameraZoomLevel(100);
}

void SurfaceWindow::showEvent(QShowEvent *event)
{
    // Not in the constructor: the orthographic camera needs a non-empty view.
    m_graph->setOrthoProjection(true);
    refresh();
    QWidget::showEvent(event);
}

void SurfaceWindow::updateDrawMode()
{
    m_series->setDrawMode(m_meshCheckBox->isChecked() ? QSurface3DSeries::DrawSurfaceAndWireframe
                                                      : QSurface3DSeries::DrawSurface);
}

void SurfaceWindow::refresh()
{
    const QImage &image = m_document->image();
    if (image.width() < 2 || image.height() < 2) { // a surface needs 2 x 2 samples
        m_series->dataProxy()->resetArray();
        return;
    }

    // Gray images: their levels, not their (false) colours.
    const bool indexed = ImageOps::isIndexed(image);
    const auto channel = m_channelBox->currentData().value<ImageOps::Channel>();
    m_channelBox->setEnabled(!indexed);
    const auto height = [&](int x, int y) {
        return float(indexed ? image.pixelIndex(x, y)
                             : ImageOps::channelValue(image.pixel(x, y), channel));
    };

    const int step = m_stepSlider->value();
    const QList<int> columns = samples(image.width(), step);
    QSurfaceDataArray rows;
    for (int y : samples(image.height(), step)) {
        QSurfaceDataRow row;
        row.reserve(columns.size());
        for (int x : columns)
            row.append(QSurfaceDataItem(float(x), height(x, y), float(y)));
        rows.append(std::move(row));
    }
    m_series->dataProxy()->resetArray(std::move(rows));

    const auto [min, max] =
        indexed ? ImageOps::ValueRange{0, 255} : ImageOps::channelRange(channel);
    m_graph->axisY()->setRange(float(min), float(max));
    m_graph->axisY()->setTitle(indexed ? tr("level") : m_channelBox->currentText());

    m_graph->axisX()->setRange(0, float(image.width() - 1));
    m_graph->axisZ()->setRange(0, float(image.height() - 1));
    // Keep the proportions of the image.
    m_graph->setHorizontalAspectRatio(double(image.width()) / image.height());
}
