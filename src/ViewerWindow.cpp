// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#include "ViewerWindow.h"
#include "nxv_version.h"

#include "FileListWindow.h"
#include "HistogramWindow.h"
#include "ImageOps.h"
#include "ImageView.h"
#include "ProfileWindow.h"
#ifdef NXV_HAVE_SURFACE_VIEW
#include "SurfaceWindow.h"
#endif

#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QImageReader>
#include <QImageWriter>
#include <QInputDialog>
#include <QMessageBox>
#include <QMimeData>
#include <QScreen>
#include <QScrollBar>
#include <QTextBrowser>
#include <QTextStream>
#include <QTimer>

#include <algorithm>

namespace {

constexpr double KeyZoomStep = 0.12;
constexpr int KeyScrollStep = 10;
constexpr int FitScreenMargin = 64;

// "Images (*.png *.jpg ...)" for the formats Qt can read or write.
QString imageFileFilter(const QList<QByteArray> &formats)
{
    QStringList patterns;
    for (const QByteArray &format : formats)
        patterns << QStringLiteral("*.") + QString::fromLatin1(format);
    return QObject::tr("Images (%1)").arg(patterns.join(u' '));
}

QImage splashImage()
{
    return ImageOps::toWorkingFormat(QImage(QStringLiteral(":/images/start.png")));
}

std::unique_ptr<QTextBrowser> createHelpWindow()
{
    auto help = std::make_unique<QTextBrowser>();
    help->setWindowTitle(QObject::tr("NxV - Help"));
    help->setOpenExternalLinks(true);
    help->resize(800, 600);
    QFile file(QStringLiteral(":/help/help.md"));
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString markdown = QString::fromUtf8(file.readAll());
        markdown.replace(QStringLiteral("@NXV_VERSION@"), QStringLiteral(NXV_VERSION));
        help->setMarkdown(markdown);
    }
    return help;
}

} // namespace

ViewerWindow::ViewerWindow(const QStringList &files)
    : m_document(new ImageDocument(this))
    , m_view(new ImageView(m_document, this))
    , m_histogramWindow(std::make_unique<HistogramWindow>(m_document))
    , m_profileWindow(std::make_unique<ProfileWindow>(m_document))
    , m_fileListWindow(std::make_unique<FileListWindow>())
    , m_helpWindow(createHelpWindow())
#ifdef NXV_HAVE_SURFACE_VIEW
    , m_surfaceWindow(std::make_unique<SurfaceWindow>(m_document))
#endif
{
    setWindowIcon(QIcon(QStringLiteral(":/icons/icon.png")));
    setWidgetResizable(true);
    setWidget(m_view);
    setAcceptDrops(true);
    viewport()->setAcceptDrops(true);
    QPalette palette = viewport()->palette();
    palette.setColor(QPalette::Window, Qt::black);
    viewport()->setPalette(palette);

    m_profileWindow->resize(512, 320);
    QList<QWidget *> toolWindows = {m_histogramWindow.get(), m_profileWindow.get(),
                                    m_fileListWindow.get(), m_helpWindow.get()};
#ifdef NXV_HAVE_SURFACE_VIEW
    toolWindows << m_surfaceWindow.get();
#endif
    for (QWidget *window : std::as_const(toolWindows)) {
        window->setWindowIcon(windowIcon());
        // Closing the viewer quits NxV, even if tool windows are open.
        window->setAttribute(Qt::WA_QuitOnClose, false);
        // Keep the keyboard on the viewer when showing a tool.
        window->setAttribute(Qt::WA_ShowWithoutActivating);
    }

    connect(m_view, &ImageView::cropRequested, this, &ViewerWindow::crop);
    connect(m_view, &ImageView::profileLineSelected, m_profileWindow.get(),
            &ProfileWindow::setLine);
    connect(m_view, &ImageView::colorIndexPicked, m_histogramWindow.get(),
            &HistogramWindow::selectColorIndex);
    connect(m_fileListWindow.get(), &FileListWindow::fileActivated, this,
            [this](int index) { showFile(index, ImageDocument::ColorTablePolicy::Keep); });
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, &ViewerWindow::onFileChanged);

    if (files.isEmpty())
        showSplash();
    else
        openFiles(files);
    m_view->setFocus();
}

ViewerWindow::~ViewerWindow() = default;

QString ViewerWindow::currentFile() const
{
    return m_files.value(m_currentIndex);
}

void ViewerWindow::resizeToCanvas(QSize size)
{
    const int frame = 2 * frameWidth();
    const QSize available = screen()->availableGeometry().size();
    resize((size + QSize(frame, frame)).boundedTo(available));
}

// --- Loading and navigation -------------------------------------------------

void ViewerWindow::openFiles(const QStringList &files)
{
    if (!m_watcher.files().isEmpty())
        m_watcher.removePaths(m_watcher.files());
    m_files = files;
    m_currentIndex = -1;
    m_crop.reset();
    m_view->setCrop(std::nullopt);
    m_view->clearSelection();
    m_fileListWindow->setFiles(m_files);
    showFile(0, ImageDocument::ColorTablePolicy::Reset);
    m_view->setZoom(1.0);
}

// Displays m_files[index]. With ColorTablePolicy::Keep, the colour table and
// the crop of the previous image are applied to the new one, to compare
// images of a series.
void ViewerWindow::showFile(int index, ImageDocument::ColorTablePolicy policy)
{
    if (index < 0 || index >= m_files.size())
        return;

    if (index != m_currentIndex && !currentFile().isEmpty())
        m_watcher.removePath(currentFile());
    m_currentIndex = index;
    const QString path = currentFile();

    QImage image = ImageOps::readImage(path);
    if (image.isNull()) {
        image = splashImage();
        setWindowTitle(tr("%1 : cannot read image").arg(path));
    } else {
        setWindowTitle(path);
        // Editors often replace files, which removes them from the watcher.
        if (!m_watcher.files().contains(path))
            m_watcher.addPath(path);
    }

    m_document->setOriginal(image);
    if (m_crop)
        image = image.copy(*m_crop);
    m_document->replaceImage(image, policy);
    m_fileListWindow->setCurrentIndex(index);
}

void ViewerWindow::showSplash()
{
    const QImage splash = splashImage();
    m_document->setOriginal(splash);
    m_document->replaceImage(splash);
    setWindowTitle(QStringLiteral("NxV"));
}

void ViewerWindow::reloadCurrentFile()
{
    showFile(m_currentIndex, ImageDocument::ColorTablePolicy::Keep);
}

void ViewerWindow::onFileChanged(const QString &path)
{
    // Wait a little: the program writing the file may not be done yet.
    if (path == currentFile())
        QTimer::singleShot(100, this, &ViewerWindow::reloadCurrentFile);
}

void ViewerWindow::openFilesInteractive()
{
    const QString directory =
        m_files.isEmpty() ? QDir::homePath() : QFileInfo(currentFile()).absolutePath();
    const QStringList files = QFileDialog::getOpenFileNames(
        this, tr("Open Images"), directory, imageFileFilter(QImageReader::supportedImageFormats()));
    if (!files.isEmpty())
        openFiles(files);
}

// --- Saving -----------------------------------------------------------------

void ViewerWindow::saveImageInteractive()
{
    if (m_saveDirectory.isEmpty()) {
        m_saveDirectory =
            m_files.isEmpty() ? QDir::homePath() : QFileInfo(currentFile()).absolutePath();
    }

    QFileDialog dialog(this, tr("Save Image"), m_saveDirectory,
                       imageFileFilter(QImageWriter::supportedImageFormats()));
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setDefaultSuffix(QStringLiteral("png"));
    if (dialog.exec() != QDialog::Accepted || dialog.selectedFiles().isEmpty())
        return;

    const QString path = dialog.selectedFiles().constFirst();
    m_saveDirectory = QFileInfo(path).absolutePath();
    if (!image().save(path, nullptr, 100))
        QMessageBox::warning(this, tr("Save Image"), tr("Could not save %1.").arg(path));
}

// Saves the cropped part of the image next to the source file, with a text
// file holding the crop geometry and a user annotation:
//   <name>_Crop_<x>_<y>_<height>_<width>.<ext> and .txt
void ViewerWindow::saveCropAnnotation()
{
    QRect rect;
    QImage cropped;
    if (m_crop) {
        rect = *m_crop;
        cropped = image();
    } else if (const auto pending = m_view->pendingCrop()) {
        rect = *pending;
        cropped = image().copy(rect);
    } else {
        return;
    }

    const QFileInfo source(currentFile());
    if (!source.exists())
        return;

    bool ok = false;
    const QString annotation = QInputDialog::getText(this, tr("Crop Annotation"), tr("Text:"),
                                                     QLineEdit::Normal, source.baseName(), &ok);
    if (!ok || annotation.isEmpty())
        return;

    const QString stem = QStringLiteral("%1/%2_Crop_%3_%4_%5_%6")
                             .arg(source.path(), source.baseName())
                             .arg(rect.x())
                             .arg(rect.y())
                             .arg(rect.height())
                             .arg(rect.width());
    const QString imagePath = stem + u'.' + source.completeSuffix();
    QFile text(stem + QStringLiteral(".txt"));
    if (!cropped.save(imagePath) || !text.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, tr("Crop Annotation"), tr("Could not save %1.").arg(stem));
        return;
    }
    QTextStream(&text) << rect.x() << ' ' << rect.y() << ' ' << rect.height() << ' ' << rect.width()
                       << ' ' << annotation;
}

// --- Image transformations --------------------------------------------------

void ViewerWindow::replaceImage(const QImage &image)
{
    m_document->replaceImage(image, ImageDocument::ColorTablePolicy::Reset);
}

void ViewerWindow::crop(QRect rect)
{
    if (m_crop)
        return; // one crop at a time: restore the original first (Esc)
    m_crop = rect;
    m_view->setCrop(rect);
    replaceImage(image().copy(rect));
}

void ViewerWindow::restoreOriginal()
{
    m_crop.reset();
    m_view->setCrop(std::nullopt);
    m_view->clearSelection();
    replaceImage(m_document->original());
}

// --- Window management ------------------------------------------------------

void ViewerWindow::toggleWindow(QWidget *window)
{
    if (window->isVisible()) {
        window->hide();
    } else {
        window->show();
        window->raise();
    }
}

void ViewerWindow::fitToScreen(bool widthOnly)
{
    showMaximized();
    const QSize available =
        screen()->availableGeometry().size() - QSize(FitScreenMargin, FitScreenMargin);
    const double widthZoom = double(available.width()) / image().width();
    const double heightZoom = double(available.height()) / image().height();
    m_view->setZoom(widthOnly ? widthZoom : std::min(widthZoom, heightZoom));
}

void ViewerWindow::resetZoom()
{
    showNormal();
    m_view->setZoom(1.0);
    resizeToCanvas(image().size());
#ifdef NXV_HAVE_SURFACE_VIEW
    m_surfaceWindow->resetView();
#endif
}

void ViewerWindow::keyPressEvent(QKeyEvent *event)
{
    using Policy = ImageDocument::ColorTablePolicy;
    QScrollBar *hbar = horizontalScrollBar();
    QScrollBar *vbar = verticalScrollBar();

    switch (event->key()) {
    // Tool windows.
    case Qt::Key_A:
        toggleWindow(m_fileListWindow.get());
        break;
    case Qt::Key_E:
        toggleWindow(m_histogramWindow.get());
        break;
    case Qt::Key_P:
        toggleWindow(m_profileWindow.get());
        break;
    case Qt::Key_D:
    case Qt::Key_F:
#ifdef NXV_HAVE_SURFACE_VIEW
        if (event->key() == Qt::Key_D)
            toggleWindow(m_surfaceWindow.get());
        else
            m_surfaceWindow->exportView();
#else
        QMessageBox::information(this, tr("3D View"),
                                 tr("This NxV was built without the 3D view (Qt Graphs)."));
#endif
        break;
    case Qt::Key_F1:
        toggleWindow(m_helpWindow.get());
        break;

    // Files.
    case Qt::Key_L:
        openFilesInteractive();
        break;
    case Qt::Key_S:
        saveImageInteractive();
        break;
    case Qt::Key_F2:
        saveCropAnnotation();
        break;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        reloadCurrentFile();
        break;
    case Qt::Key_PageUp:
        showFile(m_currentIndex - 1, Policy::Keep);
        break;
    case Qt::Key_PageDown:
        showFile(m_currentIndex + 1, Policy::Keep);
        break;
    case Qt::Key_Home:
        showFile(0, Policy::Keep);
        break;
    case Qt::Key_End:
        showFile(int(m_files.size()) - 1, Policy::Keep);
        break;

    // Image transformations.
    case Qt::Key_I: {
        QImage inverted = image();
        inverted.invertPixels();
        replaceImage(inverted);
        break;
    }
    case Qt::Key_H:
        replaceImage(ImageOps::flippedTopBottom(image()));
        break;
    case Qt::Key_V:
        replaceImage(ImageOps::flippedLeftRight(image()));
        break;
    case Qt::Key_T:
        replaceImage(ImageOps::transposed(image()));
        break;
    case Qt::Key_Escape:
        restoreOriginal();
        break;

    // Zoom and scrolling.
    case Qt::Key_Plus:
    case Qt::Key_Equal:
        m_view->zoomBy(KeyZoomStep);
        break;
    case Qt::Key_Minus:
        m_view->zoomBy(-KeyZoomStep);
        break;
    case Qt::Key_F5:
        resetZoom();
        break;
    case Qt::Key_O:
        fitToScreen(false);
        break;
    case Qt::Key_U:
        fitToScreen(true);
        break;
    case Qt::Key_Up:
        vbar->setValue(vbar->value() - KeyScrollStep);
        break;
    case Qt::Key_Down:
        vbar->setValue(vbar->value() + KeyScrollStep);
        break;
    case Qt::Key_Left:
        hbar->setValue(hbar->value() - KeyScrollStep);
        break;
    case Qt::Key_Right:
        hbar->setValue(hbar->value() + KeyScrollStep);
        break;

    case Qt::Key_Q:
        close();
        break;
    default:
        event->ignore();
    }
}

void ViewerWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls())
        event->acceptProposedAction();
}

void ViewerWindow::dropEvent(QDropEvent *event)
{
    const qsizetype firstNew = m_files.size();
    for (const QUrl &url : event->mimeData()->urls()) {
        if (url.isLocalFile() && QFileInfo::exists(url.toLocalFile()))
            m_files.append(url.toLocalFile());
    }
    if (m_files.size() == firstNew)
        return;
    event->acceptProposedAction();
    m_fileListWindow->setFiles(m_files);
    showFile(int(firstNew), ImageDocument::ColorTablePolicy::Keep);
}

void ViewerWindow::closeEvent(QCloseEvent *event)
{
    m_histogramWindow->close();
    m_profileWindow->close();
    m_fileListWindow->close();
    m_helpWindow->close();
#ifdef NXV_HAVE_SURFACE_VIEW
    m_surfaceWindow->close();
#endif
    QScrollArea::closeEvent(event);
}
