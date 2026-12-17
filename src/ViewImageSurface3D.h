#ifndef VIEWIMAGESURFACE3D_H
#define VIEWIMAGESURFACE3D_H

#include <QWidget>
#include <QString>
#include <qwtplot3d-qt4/qwt3d_surfaceplot.h>

using namespace Qwt3D;

class QImage;
class QGridLayout;
class FunctionImage3D;
class Bar3D;
class QHideEvent;
class QSlider;
class QCheckBox;
class QVBoxLayout;
class QHBoxLayout;

class ViewImageSurface3D : public QWidget {
  Q_OBJECT

public:
        ViewImageSurface3D(QWidget *parent=0);
	~ViewImageSurface3D();

public slots:
	void getPtrImage(QImage*);
	void saveView(QString filename);
	void restoreView();

signals:
	void windowClosed();

protected:
	void closeEvent(QCloseEvent *event);

private slots:

	void sliderChanged(int);
	void stateGridChanged(int);


private:
	void updateGraph( int );

	FunctionImage3D *fimg3d;
	QHBoxLayout *grid;
	SurfacePlot* plot;
	Bar3D *bar3D;
	QSlider *slider;
	QImage *imgptr;
	int coeffMesh;
	QString lastdirVisited;
	QCheckBox *checkBoxGrid;
	QVBoxLayout *vlayout;

};


#endif
