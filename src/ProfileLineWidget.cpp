#include <QImage>
#include "ProfileLineWidget.h"
#include <qwt-qt4/qwt_plot_curve.h>


/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Contructor
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
ProfileLineWidget::ProfileLineWidget(QWidget *parent) : QwtPlot( parent ) {
  curveR = new QwtPlotCurve();
  curveG = new QwtPlotCurve();
  curveB = new QwtPlotCurve();

  curveR->setStyle(QwtPlotCurve::Steps);
  curveG->setStyle(QwtPlotCurve::Steps);
  curveB->setStyle(QwtPlotCurve::Steps);


  curveR->setPen(QPen(Qt::red));
  curveG->setPen(QPen(Qt::green));
  curveB->setPen(QPen(Qt::blue));

  setTitle( "Line Profile" );
  setAxisScale(0,0,260,0);
  setCanvasBackground(QColor(255,255,255,255));
  P1.setX(0);
  P1.setY(0);
  P2.setX(0);
  P2.setY(0);

  imgptr=NULL;

}




/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Destructor
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
ProfileLineWidget::~ProfileLineWidget() {
  delete curveR;
  delete curveG;
  delete curveB;
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// PROTECTED EVENT
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void ProfileLineWidget::closeEvent(QCloseEvent *) {
  emit( windowClosed() );
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// PUBLIC SLOTS
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void ProfileLineWidget::getPtrImage(QImage *img) {
  imgptr=img;

//   if(P1.x()>=imgptr->width()) P1.setX(imgptr->width()-1);
//   if(P1.y()>=imgptr->height()) P1.setY(imgptr->height()-1);
//   if(P2.x()>=imgptr->width()) P2.setX(imgptr->width()-1);
//   if(P2.y()>=imgptr->height()) P2.setY(imgptr->height()-1);

  imageChanged();
}

void ProfileLineWidget::imageChanged(void) {
  updateTitle();
  if(imgptr!=NULL) updateCurveValues();
  replot();
}


void ProfileLineWidget::updateLineCoordinate(QPoint start, QPoint stop) {
  P1=start;
  P2=stop;
  updateTitle();
  if(imgptr!=NULL)  updateCurveValues();
  replot();
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// PRIVATE METHOD
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void ProfileLineWidget::updateCurveValues(void) {
  QVector<double> lineR,lineG,lineB;
  QVector<double> axisX;

  QRgb pixelval;

  int d, dx, dy, aincr, bincr, xincr, yincr, x, y;
  int x1 = P1.x();
  int y1 = P1.y();
  int x2 = P2.x();
  int y2 = P2.y();

  if(P1.x()>=imgptr->width()) x1=(imgptr->width()-1);
  if(P1.y()>=imgptr->height()) y1=(imgptr->height()-1);
  if(P2.x()>=imgptr->width()) x2=(imgptr->width()-1);
  if(P2.y()>=imgptr->height()) y2=(imgptr->height()-1);

  int axis=0;

  if (abs(x2 - x1) < abs(y2 - y1)) {
    /* vertical axis */

    if (y1 > y2) {
      int tmp;
      tmp=x1;x1=x2;x2=tmp;
      tmp=y1;y1=y2;y2=tmp;
    }

    xincr = x2 > x1 ? 1 : -1;
    dy = y2 - y1;
    dx = abs(x2 - x1);
    d = 2 * dx - dy;
    aincr = 2 * (dx - dy);
    bincr = 2 * dx;
    x = x1;
    y = y1;

    pixelval=imgptr->pixel(x,y);
    lineR.append((double) (qRed(pixelval)));
    lineG.append((double) (qGreen(pixelval)));
    lineB.append((double) (qBlue(pixelval)));
    axisX.append((double) (axis));
    axis++;

    for (y = y1+1; y <= y2; ++y) {
      if (d >= 0) {
	x += xincr;
	d += aincr;
      } else
	d += bincr;

      pixelval=imgptr->pixel(x,y);
      lineR.append((double) (qRed(pixelval)));
      lineG.append((double) (qGreen(pixelval)));
      lineB.append((double) (qBlue(pixelval)));
      axisX.append((double) (axis));
      axis++;
    }

  } else {
    /* horizontal axis */

    if (x1 > x2) {
      int tmp;
      tmp=x1;x1=x2;x2=tmp;
      tmp=y1;y1=y2;y2=tmp;
    }

    yincr = y2 > y1 ? 1 : -1;
    dx = x2 - x1;
    dy = abs(y2 - y1);
    d = 2 * dy - dx;
    aincr = 2 * (dy - dx);
    bincr = 2 * dy;
    x = x1;
    y = y1;

    pixelval=imgptr->pixel(x,y);
    lineR.append((double) (qRed(pixelval)));
    lineG.append((double) (qGreen(pixelval)));
    lineB.append((double) (qBlue(pixelval)));
    axisX.append((double) (axis));
    axis++;


    for (x = x1+1; x <= x2; ++x) {
      if (d >= 0) {
	y += yincr;
	d += aincr;
      } else
	d += bincr;

      pixelval=imgptr->pixel(x,y);
      lineR.append((double) (qRed(pixelval)));
      lineG.append((double) (qGreen(pixelval)));
      lineB.append((double) (qBlue(pixelval)));
      axisX.append((double) (axis));
      axis++;

    }
  }

  curveR->setData(axisX.data(),lineR.data(),axisX.size());
  curveG->setData(axisX.data(),lineG.data(),axisX.size());
  curveB->setData(axisX.data(),lineB.data(),axisX.size());

  curveR->attach(this);
  curveG->attach(this);
  curveB->attach(this);

}

void ProfileLineWidget::updateTitle(void) {
  QString text;
  text.sprintf("Line Profile P1(%d,%d) P2(%d,%d)",P1.x(),P1.y(),P2.x(),P2.y());
  setTitle(text);
}
