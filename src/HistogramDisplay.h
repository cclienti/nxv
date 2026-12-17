#ifndef HISTOGRAMZONE_H
#define HISTOGRAMZONE_H

#include <QWidget>
#include <QString>


class QGridLayout;
class QSlider;
class QLabel;
class QPaintEvent;



class HistogramDisplay : public QWidget {
  Q_OBJECT


public:
        HistogramDisplay(QWidget *parent=0);
	~HistogramDisplay();

	uchar thresholdMax(void);
	uchar thresholdMin(void);

public slots:
	void setValues(int *);
	void setThresholdMin(uchar);
	void setThresholdMax(uchar);

signals:
	void thresholdMinChanged(uchar);
	void thresholdMaxChanged(uchar);

protected:
	void paintEvent( QPaintEvent* );
	void mousePressEvent( QMouseEvent* );
	void mouseReleaseEvent( QMouseEvent* );
	void mouseMoveEvent( QMouseEvent* );


private:
	QLabel *display;
	int *values;
	uchar thmin,thmax;
	uchar minValue,maxValue;
	uint volumeValue,nbpixels;
	bool isThMaxSelected;
	
};



#endif
