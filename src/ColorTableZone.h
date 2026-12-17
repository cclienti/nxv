#ifndef COLORTABLEZONE_H
#define COLORTABLEZONE_H

#include <QWidget>
#include <QVector>

class QMouseEvent;
class QKeyEvent;
class QPaintEvent;
class QEvent;

class ColorTableZone : public QWidget {
  Q_OBJECT


public:
	ColorTableZone(QWidget *parent=0);
	~ColorTableZone();
	void setColorTable(QVector<QRgb>, int *);
	QVector<QRgb> colorTable(void);
	void updateSelectedColorsWith(int, int, int);
	void updateColorPresent(int *);
	void selectGrayInColorTable(int);

signals:
	void colorValueSelected(QRgb);
	
protected:
	void paintEvent(QPaintEvent *);
	void mousePressEvent(QMouseEvent *);
	void mouseMoveEvent(QMouseEvent *);
	bool event(QEvent *event);

private:
	QVector<QRgb> localColorTable;
	QVector<int> *selectedColors;
	int existColor[256];
};



#endif
