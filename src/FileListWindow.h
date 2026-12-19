// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#pragma once

#include <QStringList>
#include <QWidget>

class QListWidget;

// Lists the files given to the viewer; clicking one displays it.
class FileListWindow : public QWidget {
    Q_OBJECT

public:
    explicit FileListWindow(QWidget *parent = nullptr);

    void setFiles(const QStringList &files);
    void setCurrentIndex(int index);

signals:
    void fileActivated(int index);

private:
    QListWidget *m_list;
};
