// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#pragma once

#include "ImageDocument.h"

#include <QFileSystemWatcher>
#include <QRect>
#include <QScrollArea>
#include <QStringList>

#include <memory>
#include <optional>

class FileListWindow;
class HistogramWindow;
class ImageView;
class ProfileWindow;
class QTextBrowser;
class SurfaceWindow;

// The main window: shows the current image of a file list and dispatches the
// keyboard commands (see resources/help.html). The tool windows are separate
// top-level windows toggled from here.
class ViewerWindow : public QScrollArea {
    Q_OBJECT

public:
    explicit ViewerWindow(const QStringList &files);
    ~ViewerWindow() override;

    ImageView *view() const { return m_view; }
    const QImage &image() const { return m_document->image(); }

    // Resizes the window to show `size` pixels of the canvas, within the screen.
    void resizeToCanvas(QSize size);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private:
    // Loading and navigation.
    void openFiles(const QStringList &files);
    void showFile(int index, ImageDocument::ColorTablePolicy policy);
    void showSplash();
    void reloadCurrentFile();
    void onFileChanged(const QString &path);
    void openFilesInteractive();

    // Saving.
    void saveImageInteractive();
    void saveCropAnnotation();

    // Image transformations.
    void replaceImage(const QImage &image);
    void crop(QRect rect);
    void restoreOriginal();

    // Window management.
    void toggleWindow(QWidget *window);
    void fitToScreen(bool widthOnly);
    void resetZoom();

    QString currentFile() const;

    ImageDocument *m_document;
    ImageView *m_view;

    QStringList m_files;
    int m_currentIndex = -1;
    std::optional<QRect> m_crop;
    QFileSystemWatcher m_watcher;
    QString m_saveDirectory;

    // Top-level tool windows, owned here.
    std::unique_ptr<HistogramWindow> m_histogramWindow;
    std::unique_ptr<ProfileWindow> m_profileWindow;
    std::unique_ptr<FileListWindow> m_fileListWindow;
    std::unique_ptr<QTextBrowser> m_helpWindow;
#ifdef NXV_HAVE_SURFACE_VIEW
    std::unique_ptr<SurfaceWindow> m_surfaceWindow;
#endif
};
