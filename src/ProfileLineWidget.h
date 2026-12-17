#ifndef PROFILELINEWIDGET_H
#define PROFILELINEWIDGET_H

#include <qwt-qt4/qwt_plot.h>

class QImage;
class QwtPlotCurve;


class ProfileLineWidget : public QwtPlot {
  Q_OBJECT


public:
        ProfileLineWidget(QWidget *parent=0);
	~ProfileLineWidget();

public slots:
	void getPtrImage(QImage*);
	void imageChanged(void);
	void updateLineCoordinate(QPoint,QPoint);

signals:
	void windowClosed();

protected:
	void closeEvent(QCloseEvent *event);

private:
	QImage *imgptr;

	QwtPlotCurve *curveR,*curveG,*curveB;

	QPoint P1, P2;


	void updateCurveValues(void);
	void updateTitle(void);

};


#endif
