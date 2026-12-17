#include <QPalette>
#include <QPainter>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QEvent>
#include <QToolTip>

#include "ColorTableZone.h"


/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Contructor
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
ColorTableZone::ColorTableZone(QWidget *) {
  selectedColors=new QVector<int>(0);

}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Destructor
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
ColorTableZone::~ColorTableZone() {

}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// PUBLIC METHOD
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
QVector<QRgb> ColorTableZone::colorTable(void) {
  return localColorTable;
}

void ColorTableZone::setColorTable(QVector<QRgb> table, int *histo) {
  localColorTable = table;
  selectedColors->clear();
  updateColorPresent(histo);
  
}

void ColorTableZone::updateColorPresent(int *histo) {

  for(int i=0;i<256;i++) {
    existColor[i]=(histo[i] != 0) ? 1:0;
  }
  repaint();
}

void ColorTableZone::updateSelectedColorsWith(int R, int G, int B) {
  
  for(int i=0; i<localColorTable.size() ; i++) {
    if(selectedColors->contains(i)) {
      localColorTable[i]=qRgb(R,G,B);
    }
  }

  repaint();

}

void ColorTableZone::selectGrayInColorTable(int c) {
  int r,g,b;


  if(!selectedColors->isEmpty()) {
    selectedColors->append(c);
    r=qRed(localColorTable[selectedColors->at(0)]);
    g=qGreen(localColorTable[selectedColors->at(0)]);
    b=qBlue(localColorTable[selectedColors->at(0)]);
    updateSelectedColorsWith(r,g,b);
    emit(colorValueSelected(localColorTable[c]));
  }else {
    selectedColors->append(c);
    emit(colorValueSelected(localColorTable[c]));
  }
  

}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// PROTECTED EVENT
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void ColorTableZone::paintEvent( QPaintEvent * ) {
  QPainter p( this );
  
  p.fillRect(0,0,16*12-1,16*12-1,Qt::black);

  for(int i=0; i<localColorTable.size() ; i++) {
    int x=(i%16)*12;
    int y=i/16*12;
    if(existColor[i]==1) {
      p.fillRect(x,y,10,10,QBrush( QRgb(localColorTable[i]),Qt::SolidPattern));
      p.setPen(Qt::white);
      p.drawRect(x,y,10,10);
    }
    
  }

  for(int i=0; i<selectedColors->size() ; i++) {

    int x=((selectedColors->at(i))%16)*12;
    int y=((selectedColors->at(i))/16)*12;
    
    p.setPen( Qt::blue );
    p.drawRect(x,y,10,10);
  }
}

void ColorTableZone::mousePressEvent( QMouseEvent *event) {
  int x=event->x(), y=event->y();
  int i=x/12 + (y/12)*16;

  if((x<(16*12)) && (y<(16*12))) {

    if(event->button() == Qt::LeftButton) {

      if(i<localColorTable.size()) {
	if(existColor[i]==1) {
	  if(selectedColors->contains(i)==false) {
	    selectGrayInColorTable(i);
	  }
	}
      }
    }

    if(event->button() == Qt::RightButton) {
      selectedColors->clear();
    }
  }

  repaint();

}

void ColorTableZone::mouseMoveEvent( QMouseEvent *event) {
  int x=event->x(), y=event->y();
  int i=x/12 + (y/12)*16;

  if((x<(16*12)) && (y<(16*12))) {

    if(event->buttons() == Qt::LeftButton) {
      if(existColor[i]==1) {
	if(i<localColorTable.size()) {
	  if((selectedColors->contains(i)==false)) {
	    selectGrayInColorTable(i);
	  }
	}
      }
    }
  }
  
  repaint();

}

bool ColorTableZone::event(QEvent *event) {
  if (event->type() == QEvent::ToolTip) {
    QHelpEvent *helpEvent = static_cast<QHelpEvent *>(event);
    int x=helpEvent->x(), y=helpEvent->y();
    int i=x/12 + (y/12)*16;
    QString text;
    if(existColor[i]==1) {
      text.sprintf("%d",i);
      QToolTip::showText(helpEvent->globalPos(), text);
    }
  }
  return QWidget::event(event);
}
