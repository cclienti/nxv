#include <QGridLayout>
#include <QLabel>
#include <QSlider>
#include <QPaintEvent>
#include <QPainter>

#include "HistogramDisplay.h"


/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Contructor
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
HistogramDisplay::HistogramDisplay(QWidget *) {
  thmax=255;
  thmin=0;
  isThMaxSelected=true;
  values = new int[257];
  
  for(int i=0; i<256; i++) {
    values[i]=i;
    volumeValue+=i*i;
    nbpixels+=i;
  }
  values[256]=255;

  minValue=1;
  maxValue=255;

}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Destructor
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
HistogramDisplay::~HistogramDisplay() {
  delete display;
  delete values;
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// PUBLIC METHOD
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
uchar HistogramDisplay::thresholdMin() {
  return thmin;
}


uchar HistogramDisplay::thresholdMax() {
  return thmax;
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// PUBLIC SLOTS
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void HistogramDisplay::setValues(int *v) {
  minValue=255;
  maxValue=0;
  volumeValue=0;
  nbpixels=0;
  for(int i=0; i<256; i++) {
    values[i]=*v++;
    volumeValue+=values[i]*i;
    nbpixels+=values[i];

    if((values[i]>0) && (minValue==255)) {
      minValue=i;
    }
    if((values[i]>0)) {
      maxValue=i;
    }

  }

  values[256]=*v;

  repaint();
}


void HistogramDisplay::setThresholdMin(uchar value) {
  thmin=value;
  repaint();
}


void HistogramDisplay::setThresholdMax(uchar value) {
  thmax=value;
  repaint();
}



/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// PROTECTED EVENT
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void HistogramDisplay::paintEvent( QPaintEvent* ) {
  
  QPainter p( this );
  QString text;
  int h=0;

  p.fillRect(0,0,width()-1,height()-1,Qt::white);
  p.setPen(Qt::black);
  p.drawRect(0,0,width()-1,height()-1);


  for(int i=0;i<256;i++) {
    h=(values[i]*150)/values[256];
    p.setPen(Qt::blue);
    if(values[i]!=0) p.drawLine(i+10,height()-11,i+10,height()-11-h);
   
  }

  //display axis
  p.setPen(Qt::black);
  p.drawLine(9,height()-10, 280, height()-10);
  p.drawLine(9,height()-10, 9, height()-180);

  for(int i=10; i<280 ; i+=10)
    p.drawLine(i, height()-10, i, height()-5);

  for(int i=10 ; i<170 ; i+=10)
    p.drawLine(10,height()-i,5,height()-i);

  p.drawLine(9,height()-180,6,height()-175);
  p.drawLine(9,height()-180,12,height()-175);
  p.drawText(3,height()-185,QString("H"));
  p.drawLine(280,height()-10,275, height()-7);
  p.drawLine(280,height()-10,275, height()-13);
  p.drawText(285,height()-7,QString("x"));

  

  //display threshold
  p.setPen(Qt::green);
  p.drawLine(10+thmin, height()-11, 10+thmin, height()-170);
  text.sprintf("%d",thmin);
  p.drawText(10+thmin,height()-172,QString(text));

  p.setPen(Qt::red);
  p.drawLine(10+thmax, height()-11, 10+thmax, height()-170);
  text.sprintf("%d",thmax);
  p.drawText(13+thmax,height()-163,QString(text));

    
  if(thmin<thmax) {    
    p.fillRect(thmin+11,height()-160,thmax-thmin,150,QBrush(Qt::cyan, Qt::Dense6Pattern));
  }else {
    p.fillRect(thmin+11,height()-160,255-thmin,150,QBrush(Qt::cyan, Qt::Dense6Pattern));
    p.fillRect(11,height()-160,thmax,150,QBrush(Qt::cyan, Qt::Dense6Pattern));
  }
  
  
  p.setPen(Qt::black);
  text.sprintf("min=%d",minValue);
  p.drawText(270,height()-130,QString(text));
  text.sprintf("max=%d",maxValue);
  p.drawText(270,height()-115,QString(text));
  text.sprintf("mean=%.3f",((float) (volumeValue))/((float) (nbpixels)));
  p.drawText(270,height()-100,QString(text));
 

}



void  HistogramDisplay::mousePressEvent( QMouseEvent *event ) {
  int x=event->x();

  if(x<10) x=10;
  if(x>265) x=265;


  if(event->button() == Qt::LeftButton) {
    if((x<thmax+10+5) && (x>thmax+10-5)) {
      thmax=x-10;
      isThMaxSelected=true;
    }else if((x<thmin+10+5) && (x>thmin+10-5)){
      thmin=x-10;
      isThMaxSelected=false;
    }

    repaint();
  }else if(event->button() == Qt::RightButton) {
    int dx=thmin-thmax;
    if((x-10+dx>=0)&&(x-10+dx<=255)) {
      thmax=x-10;
      thmin=thmax+dx;
    }
  }

}

void  HistogramDisplay::mouseReleaseEvent( QMouseEvent *) {
  emit( thresholdMinChanged(thmin) );
  emit( thresholdMaxChanged(thmax) );
}

void  HistogramDisplay::mouseMoveEvent( QMouseEvent *event ) {
  int x=event->x();


  if(x<10) x=10;
  if(x>265) x=265;

  if(event->buttons() == Qt::LeftButton) {
    if(isThMaxSelected) 
      thmax=x-10;
    else
      thmin=x-10;
  }else if(event->buttons() == Qt::RightButton) {
    int dx=thmin-thmax;
    if((x-10+dx>=0)&&(x-10+dx<=255)) {
      thmax=x-10;
      thmin=x-10+dx;
    }
  }

  repaint();

}

