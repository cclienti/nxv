#ifndef IMDISPLAYWIDGET_H
#define IMDISPLAYWIDGET_H

#include <QWidget>
#include <QString>
#include <QPoint>
#include "ImageProcessing.h"

class QImage;
class QScrollArea;
class QLabel;
class QStringList;
class QFileSystemWatcher;
class QDesktopWidget;


class ImDisplayWidget : public QWidget {
  Q_OBJECT
	
public:
	ImDisplayWidget( QStringList *filelist, QWidget *parent=0 );
	ImDisplayWidget( QImage *img, QWidget *parent );
	~ImDisplayWidget();
	void imageSize(int *, int *);

public slots:
	void cropImage(int,int,int,int);
	void invertColor(void);
	void restoreImage(void);
	void flipHorizontal(void);
	void flipVertical(void);
	void setZoomFactor(float);
	void reloadCurrentImage();
	bool loadImageInList(int);
	bool loadNextImageInList();
	bool loadPreviousImageInList();
	bool loadLastImageInList();
	bool loadFirstImageInList();
	void loadImage(QStringList *);
	void saveImage(QString);
	void saveAnnotationImage();

	void imageChanged(void);

	void histoWindowClose();
	void view3dWindowClose();
	void profileWindowClose();
	void fileListWindowClose();

signals:
	void closeWindow(void);
	void sendPtrImage(QImage*);
	void sendPtrImageToView3D(QImage*);
	void sendPtrImageKpPrevSet(QImage*);
	void zoomFactorChanged( float );
	void newProfileCoord(QPoint,QPoint);
	void colorSelected(int);
	void hideHisto();
	void hideProfile();
	void hideHelp();
	void hide3D();
	void hideFileList();
	void showHisto();
	void showProfile();
	void showFileList();
	void updateFileList(QStringList);
	void showHelp();
	void show3D();
	void save3Dview(QString filename);
	void zoomFactorInit();

protected:
	virtual void paintEvent( QPaintEvent* );
	virtual void wheelEvent( QWheelEvent* );
	virtual void mousePressEvent(QMouseEvent *);
	virtual void mouseReleaseEvent(QMouseEvent *);
	virtual void mouseMoveEvent(QMouseEvent *);
	virtual void keyPressEvent(QKeyEvent *);
	virtual void keyReleaseEvent(QKeyEvent *);
	virtual void dropEvent(QDropEvent *);
	virtual void dragMoveEvent(QDragMoveEvent *);
	virtual void dragEnterEvent(QDragEnterEvent *);

private slots:
	void fileChanged(const QString &);

protected:
	void resizeScreen();
	void checkLabelPixCoordinates(int);

	ImageProcessing im;
        void initWidget(QWidget *parent);
	void displayCoordinate(QPoint *, bool);
	void displayAdvancedCropCoordinate(void);
	void mapCoordinate(QPoint *);
	void normRectDescPoint(QPoint *, QPoint *);
	
	QString saveDialog(QString filetype, QString DefaultType);
	void loadImageInteractive(void);
	void saveImageInteractive(void);
	void update3dView(QImage *);
	
	QImage *myimage,*mySavedImage;
	QScrollArea *parentScroll;
	QLabel *labelPixInfo;

	QFileSystemWatcher *filewatch;

	float zoomFactor;
	QPoint moveMeasure;
	QPoint offsetImage;
	QPoint selCropStart, selCropStop;
	QPoint selProfileStart, selProfileStop;
	
	bool helpShow;
	bool profileShow;
	bool histoShow;
	bool view3dShow;
	bool fileListShow;
	bool mainShow;
	bool showSelection;
	bool ctrlKeyPressed;

	bool cropAdvanced;
	bool shiftKeyPressed;



	bool isCrop;

	QStringList listfile;
	int indexfile;
	QString savedFileDir;


};

#endif
