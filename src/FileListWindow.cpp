// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#include "FileListWindow.h"

#include <QListWidget>
#include <QSignalBlocker>
#include <QVBoxLayout>

FileListWindow::FileListWindow(QWidget *parent) : QWidget(parent), m_list(new QListWidget)
{
    setWindowTitle(tr("NxV - Files"));
    resize(400, 400);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_list);

    connect(m_list, &QListWidget::itemClicked, this,
            [this](QListWidgetItem *item) { emit fileActivated(m_list->row(item)); });
}

void FileListWindow::setFiles(const QStringList &files)
{
    m_list->clear();
    m_list->addItems(files);
}

void FileListWindow::setCurrentIndex(int index)
{
    const QSignalBlocker blocker(m_list);
    m_list->setCurrentRow(index);
}
