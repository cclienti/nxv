#ifndef FILELISTWIDGET_H
#define FILELISTWIDGET_H



#include <QWidget>
#include <QString>
#include <QStringList>
#include <QAbstractListModel>

class QStringList;
class QListWidget;
class QHBoxLayout;
class QListWidgetItem;





class FileListWidget : public QWidget {
  Q_OBJECT

public:
  FileListWidget(QWidget *parent=0);
  ~FileListWidget();
  
public slots:
  void updateList(QStringList);

signals:
  void fileSelected(int number);
  void fileListChanged(QStringList listFile);
  void windowClosed();
  
protected:
  void closeEvent(QCloseEvent *event);

private slots:
  void fileItemSelect( QListWidgetItem *);
  
private:
  int fileIndexSearch(QString filename);

  QStringList listFile;
  QListWidget *listWidget;
  QHBoxLayout *layout;

};




#endif
