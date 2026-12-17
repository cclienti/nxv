#include <QApplication>
#include <QDesktopWidget>
#include <QImage>
#include <QPainter>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QLabel>
#include <QStringList>
#include <QRgb>
#include <QUrl>
#include <QList>
#include <QFileDialog>
#include <QFileSystemWatcher>
#include <QDropEvent>
#include <QIcon>
#include <QDebug>
#include <QInputDialog>
#include <QFile>
#include <QTextStream>

#include "ImDisplayWidget.h"
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Contructor
// Load image from a file
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
ImDisplayWidget::ImDisplayWidget( QStringList *filelist, QWidget *parent ) : QWidget( parent ) {
  listfile=*filelist;

  filewatch = new QFileSystemWatcher();
  parentScroll = (QScrollArea *) window();
  

  myimage = new QImage();
  if(listfile.size()!=0) {
    if(myimage->load(listfile.at(0))==false) {
      myimage->load(QString(":/images/start.png"));
      parentScroll->window()->setWindowTitle(listfile.at(0)+QString(" : FILE TYPE UNKNOWN! "));
      filewatch->addPath(".");
    }else {
      filewatch->addPath(listfile.at(0));
      parentScroll->window()->setWindowTitle(listfile.at(0));
      if(listfile.at(0)!=QString(":/images/start.png"))
	filewatch->addPath(listfile.at(0));
    }
  }else {
    myimage->load(QString(":/images/start.png"));
    listfile.append(QString(":/images/start.png"));
    parentScroll->window()->setWindowTitle(QString("nxv"));
    filewatch->addPath(".");
  }


  mySavedImage = new QImage( *myimage );
  indexfile=0;
  initWidget(parent);

  connect(filewatch,SIGNAL(fileChanged(const QString &)),this,SLOT(fileChanged(const QString &)));
  

}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Contructor
// Load image from anoter Image
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
ImDisplayWidget::ImDisplayWidget( QImage *img, QWidget *parent ) : QWidget( parent ) {
  myimage = new QImage( *img );
  mySavedImage = new QImage( *img );
  listfile.clear();
  indexfile=0;
  parentScroll = (QScrollArea *) parent;
  initWidget(parent); 
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Contructor Common part
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void ImDisplayWidget::initWidget(QWidget *parent) {
  QPalette pal;
  parent->setWindowIcon(QIcon(":/icons/icon.png"));

  pal.setColor( QPalette::Background, QColor( Qt::black ) );
  pal.setColor( QPalette::Foreground, QColor( Qt::white ) );

  labelPixInfo = new QLabel(QString(""),parent,0);
 
  labelPixInfo->setPalette(pal);
  labelPixInfo->setFrameStyle( QFrame::Box | QFrame::Plain );
  labelPixInfo->setGeometry(QRect(2,2,400,22));
  labelPixInfo->setAutoFillBackground ( true );
  labelPixInfo->hide();
  
  QFont font;
  font.setFamily("Monospace");
  labelPixInfo->setFont(font);

  zoomFactor = 1;

  isCrop=false;
  mainShow=true;

  histoShow=false;
  view3dShow=false;
  showSelection=false;
  ctrlKeyPressed = false;
  helpShow = false;
  profileShow = false;
  fileListShow=false;

  shiftKeyPressed = false;
  cropAdvanced = false;

  setMinimumSize( (int) (myimage->width()*zoomFactor), (int) (myimage->height()*zoomFactor) );

  setAcceptDrops(true);
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Destructor
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
ImDisplayWidget::~ImDisplayWidget() {

}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// PUBLIC SLOTS
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////

void ImDisplayWidget::histoWindowClose() {
  histoShow=false;
}

void ImDisplayWidget::view3dWindowClose() {
  view3dShow=false;
}

void ImDisplayWidget::profileWindowClose() {
  profileShow=false;
}

void ImDisplayWidget::fileListWindowClose() {
  fileListShow=false;
}


/*************************************************
 get image size (width & height)
**************************************************/
void ImDisplayWidget::imageSize(int *width, int *height) {
  *width = myimage->width();
  *height = myimage->height();
}

/*************************************************
 Crop Image. rectangle start (x,y) stop (x+width-1,y+width-1)
**************************************************/
void ImDisplayWidget::cropImage(int x, int y, int width, int height) {
  if(!isCrop) {
    QImage myimagenew(myimage->copy(x,y,width,height));
    delete myimage;
    myimage = new QImage(myimagenew);
    emit( sendPtrImage(myimage) );
    emit( sendPtrImageToView3D(myimage) );
    update3dView(myimage);
    repaint();
  }
}


/*************************************************
 Invert Color
**************************************************/
void ImDisplayWidget::invertColor(void) {
  myimage->invertPixels(QImage::InvertRgb);
  emit( sendPtrImage(myimage) );
  emit( sendPtrImageToView3D(myimage) );
  update3dView(myimage);
  repaint();
}

/*************************************************
 Restore the original image
**************************************************/
void ImDisplayWidget::restoreImage(void) {
  delete myimage;
  myimage = new QImage(*mySavedImage);
  //*myimage = *mySavedImage;
  isCrop=false;
  cropAdvanced = false;
  showSelection = false;
  labelPixInfo->hide();
  emit( sendPtrImage(myimage) );
  emit( sendPtrImageToView3D(myimage) );
  repaint();
  update3dView(myimage);
}

/*************************************************
 Flip image corresponding to a centered horizontal axis
**************************************************/
void ImDisplayWidget::flipHorizontal(void) {
  *myimage=myimage->mirrored(false);
  emit( sendPtrImage(myimage) );
  emit( sendPtrImageToView3D(myimage) );
  update3dView(myimage);
  repaint();
}

/*************************************************
 Flip image corresponding to a centered vertical axis
**************************************************/
void ImDisplayWidget::flipVertical(void) {
  *myimage=myimage->mirrored(true);
  *myimage=myimage->mirrored(false);
  emit( sendPtrImage(myimage) );
  emit( sendPtrImageToView3D(myimage) );
  update3dView(myimage);
  repaint();
}

/*************************************************
 Change the zoom Factor
**************************************************/
void ImDisplayWidget::setZoomFactor( float f ) {
  int w, h;
	
  QScrollBar *hbar = parentScroll->horizontalScrollBar();
  QScrollBar *vbar = parentScroll->verticalScrollBar();
  int hpos = hbar->value() - hbar->minimum();
  int vpos = vbar->value() - vbar->minimum();
  int hsize = hbar->minimum() - hbar->maximum();
  int vsize = vbar->minimum() - vbar->maximum();
  float hprop = ((float) hsize) / ((float) hpos);
  float vprop = ((float) vsize) / ((float) vpos);

  if( f == zoomFactor )
    return;

  zoomFactor = f;
  emit( zoomFactorChanged( zoomFactor ) );

  w = (int) (myimage->width()*zoomFactor);
  h = (int) (myimage->height()*zoomFactor);
  setMinimumSize( w, h );

	
  QWidget *p = parentScroll;
  if( p )
    resize( p->width(), p->height() );

  repaint();	

  hsize = hbar->minimum() - hbar->maximum();
  vsize = vbar->minimum() - vbar->maximum();
  hpos = (int) (((float) hsize) / hprop);
  vpos = (int) (((float) vsize) / vprop);

  hbar->setValue(hpos);
  vbar->setValue(vpos);
}

/*************************************************
 Reload the current image from file
**************************************************/
void ImDisplayWidget::reloadCurrentImage() {

  delete myimage;
  delete mySavedImage;
  

  myimage = new QImage();
  if(myimage->load(listfile.at(indexfile))==false) {
    myimage->load(QString(":/images/start.png"));
    parentScroll->window()->setWindowTitle(listfile.at(indexfile)+QString(" : FILE TYPE UNKNOWN! "));
  }else {
    parentScroll->window()->setWindowTitle(listfile.at(indexfile));
  }

  mySavedImage = new QImage( *myimage );

  if(isCrop) {
    QImage myimagenew(myimage->copy(selCropStart.x(),
				    selCropStart.y(),
				    selCropStop.x()-selCropStart.x()+1,
				    selCropStop.y()-selCropStart.y()+1));
    delete myimage;
    myimage = new QImage(myimagenew);
  }


  emit( sendPtrImageKpPrevSet(myimage) );
  emit( sendPtrImageToView3D(myimage) );
  update3dView(myimage);

  repaint();  


}

/*************************************************
 Load the image number "num" in file list
**************************************************/
bool ImDisplayWidget::loadImageInList(int num) {
  if((num<=listfile.size()-1)&&(num>=0)) {
    delete myimage;
    delete mySavedImage;

    filewatch->removePath(listfile.at(indexfile));

    indexfile=num;
    myimage = new QImage();
    if(myimage->load(listfile.at(indexfile))==false) {
      myimage->load(QString(":/images/start.png"));
      parentScroll->window()->setWindowTitle(listfile.at(indexfile)+QString(" : FILE TYPE UNKNOWN! "));
    }else {
      parentScroll->window()->setWindowTitle(listfile.at(indexfile));
      if(listfile.at(indexfile)!=QString(":/images/start.png"))
	filewatch->addPath(listfile.at(indexfile));
    }
    
    mySavedImage = new QImage( *myimage );

    setZoomFactor( zoomFactor );
 
    if(isCrop) {
      QImage myimagenew(myimage->copy(selCropStart.x(),
				      selCropStart.y(),
				      selCropStop.x()-selCropStart.x()+1,
				      selCropStop.y()-selCropStart.y()+1));
      delete myimage;
      myimage = new QImage(myimagenew);
    }


    emit( sendPtrImageKpPrevSet(myimage) );
    emit( sendPtrImageToView3D(myimage) );
 
    update3dView(myimage);
    //resizeScreen();
    repaint();


    return true;

  }else return false;

}

/*************************************************
 Load next image in file list
**************************************************/
bool ImDisplayWidget::loadNextImageInList() {
  return loadImageInList(indexfile+1);
}
/*************************************************
 Load previous image in file list
**************************************************/
bool ImDisplayWidget::loadPreviousImageInList() {
  return loadImageInList(indexfile-1);
}

/*************************************************
 Load Last image in file list
**************************************************/
bool ImDisplayWidget::loadLastImageInList() {
  return loadImageInList(listfile.size()-1);
}

/*************************************************
 Load First image in file list
**************************************************/
bool ImDisplayWidget::loadFirstImageInList() {
  return loadImageInList(0);
}

/*************************************************
 Load Image From a file
**************************************************/
void ImDisplayWidget::loadImage(QStringList *filelist) {
  if(filelist->isEmpty()) return;

  filewatch->removePath(listfile.at(indexfile));
 
  delete myimage;
  delete mySavedImage;

  listfile=*filelist;
  indexfile=0;

  myimage = new QImage();
  if(myimage->load(listfile.at(0))==false) {
    myimage->load(QString(":/images/start.png"));
    parentScroll->window()->setWindowTitle(listfile.at(0)+QString(" : FILE TYPE UNKNOWN! "));
  }else{
    parentScroll->window()->setWindowTitle(listfile.at(0));  
    if(listfile.at(0)!=QString(":/images/start.png"))
      filewatch->addPath(listfile.at(0));
  }
  mySavedImage = new QImage( *myimage );
    
  zoomFactor = 1;
  setZoomFactor( 1 );
  isCrop=false;


  emit( sendPtrImage(myimage) );
  emit( sendPtrImageToView3D(myimage) );
  emit( updateFileList(listfile) );

  update3dView(myimage);

  resizeScreen();
  repaint();

}

/*************************************************
 Save Image to a file
**************************************************/
void ImDisplayWidget::saveImage(QString file) {
  myimage->save( file, 0, 100 );
}

/*************************************************
 Save annotations of Image to a file
**************************************************/
void ImDisplayWidget::saveAnnotationImage() {
  if(!cropAdvanced && !isCrop)
    return;


  const QFileInfo  fileNameImage(listfile.at(indexfile));
  if(!fileNameImage.exists())
    return;


  const QString pathName = fileNameImage.path();
  const QString baseName = fileNameImage.baseName();
  const QString extName = fileNameImage.completeSuffix();


  bool ok;
  //releaseKeyboard();
  QString text = QInputDialog::getText(this, tr("Get Text"),
				       tr("Text:"), QLineEdit::Normal,
				       baseName, &ok);
  //grabKeyboard();
  //hide();
  //show();

  if (!ok || text.isEmpty())
    return;

  int x = selCropStart.x();
  int y = selCropStart.y();
  int width = selCropStop.x()-selCropStart.x()+1;
  int height = selCropStop.y()-selCropStart.y()+1;


  QString strX;   strX.setNum(x);
  QString strY;   strY.setNum(y); 
  QString strW;   strW.setNum(width);
  QString strH;   strH.setNum(height); 

  const QString cropInfo = "_Crop_" + strX +"_" + strY + "_" + strH + "_" + strW;
  const QString fileNameImageCrop = pathName + "/" + baseName + cropInfo + "." +extName;
  const QString fileNameImageCropTxt = pathName + "/" + baseName + cropInfo + ".txt";;

  if(isCrop){
    myimage->save(fileNameImageCrop);
  }
  else{
    QImage *myimagenew= new QImage (myimage->copy(x,y,width,height));
    myimagenew->save(fileNameImageCrop);
    delete myimagenew;
  }



  QFile file(fileNameImageCropTxt);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
    return;

  QTextStream out(&file);
  out << strX << " " << strY << " " <<  strH << " " <<  strW <<" " <<text;

}


/*************************************************
 Update 3D View if another app changed image
**************************************************/
void ImDisplayWidget::imageChanged(void) {
  update3dView(myimage);
  emit( sendPtrImageToView3D(myimage) );
  repaint();
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// PROTECTED EVENT
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////

void ImDisplayWidget::paintEvent( QPaintEvent * pevent) {
  bool drawBorder = false;
  int x1,y1,x2,y2, wh,ht;
	
  if( width() > myimage->width()*zoomFactor ) {
    offsetImage.setX((width()-((int) (myimage->width()*zoomFactor)))/2);
    drawBorder = true;
  }
  else{
    offsetImage.setX(0);
  }
	
  if( height() > myimage->height()*zoomFactor ) {
    offsetImage.setY((height()-((int) (myimage->height()*zoomFactor)))/2);
    drawBorder = true;
  }else{
    offsetImage.setY(0);    
  }

  QPainter p( this );
  p.save();
  p.translate( offsetImage.x(), offsetImage.y() );
  p.scale( zoomFactor, zoomFactor );
  p.drawImage( 0, 0, *myimage );
  p.restore();
  if( drawBorder ) {
    p.setPen( Qt::white );
    p.drawRect( offsetImage.x()-1, offsetImage.y()-1, (int) (myimage->width()*zoomFactor)+1, 
		(int) (myimage->height()*zoomFactor)+1 );
  }
  
  if(zoomFactor>=35) {
    QPen pen;
    int wStart, wLength;
    int hStart, hLength;
    QRgb pixval;
    QString tr,tg,tb;
    QRect boundbox = pevent->rect();

    wStart  = (int) (boundbox.x()/zoomFactor);
    hStart  = (int) (boundbox.y()/zoomFactor);
    wLength = (int) (boundbox.width()/zoomFactor);
    hLength = (int) (boundbox.height()/zoomFactor);

    for(int i=hStart ; i<=hStart+hLength ; i++) {
      for(int j=wStart ; j<=wStart+wLength ; j++) {
	if((i<myimage->height()) && (j<myimage->width())) {
	  x1 = (int) ( (j)*zoomFactor ) + offsetImage.x();
	  y1 = (int) ( (i)*zoomFactor ) + offsetImage.y();
	  pixval=myimage->pixel(j,i);
	  tr.setNum(qRed(pixval));
	  tg.setNum(qGreen(pixval));
	  tb.setNum(qBlue(pixval));

	  if(myimage->depth()==8) {
	    if(qRed(pixval)<140)
	      pen.setColor( QColor::fromRgb(255,255,255));
	    else
	      pen.setColor( QColor::fromRgb(0,0,0) );

	    p.setPen( pen );
	    p.drawText((int) (x1+zoomFactor/3),(int) (y1+zoomFactor/2),tr);

	  }else {
	    QColor color = QColor::fromRgb(pixval);
	    if(color.value()<140) 
	      pen.setColor( QColor::fromRgb(255,255,255));
	    else
	      pen.setColor( QColor::fromRgb(0,0,0));
	    p.setPen( pen );
	    tr.insert(0,"R:");tg.insert(0,"G:");tb.insert(0,"B:");
	    p.drawText((int) (x1+zoomFactor/3),(int) (y1+2*zoomFactor/5),tr);
	    p.drawText((int) (x1+zoomFactor/3),(int) (y1+3*zoomFactor/5),tg);
	    p.drawText((int) (x1+zoomFactor/3),(int) (y1+4*zoomFactor/5),tb);
	  }
	}
      }
    }        
  }
      
  if(showSelection) {
    if(cropAdvanced==false)
	p.setPen( Qt::red );
      else
	p.setPen( Qt::blue );

    if((ctrlKeyPressed) && cropAdvanced==false){
      x1 =(int) ((selProfileStart.x()*zoomFactor)+offsetImage.x());
      y1 =(int) ((selProfileStart.y()*zoomFactor)+offsetImage.y());
      x2 =(int) ((selProfileStop.x()*zoomFactor)+offsetImage.x());
      y2 =(int) ((selProfileStop.y()*zoomFactor)+offsetImage.y());
      wh =(int) ((x2-x1)+zoomFactor);
      ht =(int) ((y2-y1)+zoomFactor);
      p.drawLine((int)(x1+zoomFactor/2),(int)(y1+zoomFactor/2),
		 (int)(x2+zoomFactor/2),(int)(y2+zoomFactor/2));
    }else{
      x1 =(int) ((selCropStart.x()*zoomFactor)+offsetImage.x());
      y1 =(int) ((selCropStart.y()*zoomFactor)+offsetImage.y());
      x2 =(int) ((selCropStop.x()*zoomFactor)+offsetImage.x());
      y2 =(int) ((selCropStop.y()*zoomFactor)+offsetImage.y());
      wh =(int) ((x2-x1)+zoomFactor);
      ht =(int) ((y2-y1)+zoomFactor);
      p.drawRect(x1,y1,wh,ht);
    }
  }
}

void ImDisplayWidget::wheelEvent( QWheelEvent *event ) {
  float f;
  if(ctrlKeyPressed) {
    f = zoomFactor + 0.008*event->delta();
  }else {
    f = zoomFactor + 0.001*event->delta();
  }
  if( f < 32.0/myimage->width() )
    f = 32.0/myimage->width();

  setZoomFactor( f );
  setFocus(Qt::OtherFocusReason);
}

void ImDisplayWidget::mousePressEvent(QMouseEvent *event) {

  if (event->button() == Qt::LeftButton) {
    moveMeasure.setX(event->x());
    moveMeasure.setY(event->y()); 
    if(ctrlKeyPressed && histoShow) {
      int x;
      int y;
      setCursor(Qt::CrossCursor);
      mapCoordinate(&moveMeasure);
      x = (int) ((moveMeasure.x()-offsetImage.x())/zoomFactor);
      y = (int) ((moveMeasure.y()-offsetImage.y())/zoomFactor);
      if(myimage->depth()==8) emit( colorSelected(qRed(mySavedImage->pixel(x,y))) );
    }else
      setCursor(Qt::OpenHandCursor);

  }else if(event->button() == Qt::MidButton) {
    showSelection=true;
    if(ctrlKeyPressed) {
      selProfileStart.setX(event->x());
      selProfileStart.setY(event->y());
      mapCoordinate(&selProfileStart);
      displayCoordinate(&selProfileStart,true);
      selProfileStart.setX((int) ((selProfileStart.x()-offsetImage.x())/zoomFactor));
      selProfileStart.setY((int) ((selProfileStart.y()-offsetImage.y())/zoomFactor));
    }else{
      selCropStart.setX(event->x());
      selCropStart.setY(event->y());
      mapCoordinate(&selCropStart);
      displayCoordinate(&selCropStart,true);
      selCropStart.setX((int) ((selCropStart.x()-offsetImage.x())/zoomFactor));
      selCropStart.setY((int) ((selCropStart.y()-offsetImage.y())/zoomFactor));
    }
    setCursor(Qt::CrossCursor);

  }else if(event->button() == Qt::RightButton) {
    QPoint pixelInfo;
    pixelInfo.setX(event->x());
    pixelInfo.setY(event->y());
    mapCoordinate(&pixelInfo);
    displayCoordinate(&pixelInfo,true);
    setCursor(Qt::CrossCursor);
    checkLabelPixCoordinates(event->y());
 
  }

  setFocus(Qt::OtherFocusReason);
}

void ImDisplayWidget::mouseMoveEvent(QMouseEvent *event) {

  if (event->buttons() == Qt::LeftButton) {
    if(!ctrlKeyPressed) setCursor(Qt::ClosedHandCursor);

  }else if(event->buttons() == Qt::MidButton) {
    showSelection=true;
    if(ctrlKeyPressed) {
      selProfileStop.setX(event->x());
      selProfileStop.setY(event->y());
      mapCoordinate(&selProfileStop);
      displayCoordinate(&selProfileStop,true);
      selProfileStop.setX((int) ((selProfileStop.x()-offsetImage.x())/zoomFactor));
      selProfileStop.setY((int) ((selProfileStop.y()-offsetImage.y())/zoomFactor));
    }else {
      selCropStop.setX(event->x());
      selCropStop.setY(event->y());
      mapCoordinate(&selCropStop);
      displayCoordinate(&selCropStop,true);
      selCropStop.setX((int) ((selCropStop.x()-offsetImage.x())/zoomFactor));
      selCropStop.setY((int) ((selCropStop.y()-offsetImage.y())/zoomFactor));
      if(shiftKeyPressed)
	{
	  cropAdvanced = true;
	}
    }
    setCursor(Qt::CrossCursor);
    repaint();    

  }else if (event->buttons() == Qt::RightButton) {
    QPoint pixelInfo;
    pixelInfo.setX(event->x());
    pixelInfo.setY(event->y());
    mapCoordinate(&pixelInfo);
    displayCoordinate(&pixelInfo, true);
    setCursor(Qt::CrossCursor);
    checkLabelPixCoordinates(event->y());    
  }

  setFocus(Qt::OtherFocusReason);
}

void ImDisplayWidget::mouseReleaseEvent(QMouseEvent *event) {
  QScrollBar *hbar;
  QScrollBar *vbar;
  
  vbar = parentScroll->verticalScrollBar();
  hbar = parentScroll->horizontalScrollBar();

  if (event->button() == Qt::LeftButton) {
    if(!ctrlKeyPressed) {
      QPoint actualPosition;  
      
      actualPosition.setX(event->x());
      actualPosition.setY(event->y());
      
      moveMeasure = actualPosition - moveMeasure;
      
      hbar->setSliderPosition(hbar->sliderPosition()-moveMeasure.x());
      vbar->setSliderPosition(vbar->sliderPosition()-moveMeasure.y());
      
      moveMeasure = actualPosition;
    }
    setCursor(Qt::ArrowCursor);
   

  }else if(event->button() == Qt::MidButton) {
    labelPixInfo->hide();
    setCursor(Qt::ArrowCursor);
    showSelection=false;

    if(ctrlKeyPressed) {
      if(selProfileStop!=selProfileStart)
	emit ( newProfileCoord(selProfileStart,selProfileStop) );
    }else {
      if(selCropStop!=selCropStart) {      
	normRectDescPoint(&selCropStart,&selCropStop);
	
	if(!cropAdvanced)
	  {
	    cropImage(selCropStart.x(),selCropStart.y(),
		      selCropStop.x()-selCropStart.x()+1,selCropStop.y()-selCropStart.y()+1);
	    isCrop=true;
	  }
	else
	  showSelection=true;
      }
    }

    repaint();
    

  }else if(event->button() == Qt::RightButton) {
    labelPixInfo->hide();
    setCursor(Qt::ArrowCursor);
  }


  setFocus(Qt::OtherFocusReason);
}


void ImDisplayWidget::keyPressEvent(QKeyEvent *event) {
  QScrollBar *hbar;
  QScrollBar *vbar;
  
  vbar = parentScroll->verticalScrollBar();
  hbar = parentScroll->horizontalScrollBar();

  int k = event->key();

  if(k==Qt::Key_A) {
    if(fileListShow==false) {
      fileListShow=true;
      emit( showFileList() );
      emit( updateFileList(listfile) );
    }else {
      fileListShow=false;
      emit( hideFileList());
      mainShow=true;
      parentScroll->show();
    }
  }

  if(k==Qt::Key_E) {
    if(histoShow==false) {
      histoShow=true;
      emit( showHisto() );
      emit( sendPtrImage(myimage) );
    }else {
      histoShow=false;
      emit( hideHisto());
      mainShow=true;
      parentScroll->show();
    }
  }

  if(k==Qt::Key_P) {
    if(profileShow==false) {
      profileShow=true;
      emit( sendPtrImage(myimage) );
      emit( showProfile() );
    }else{
      profileShow=false;
      emit( hideProfile() );
      mainShow=true;
      parentScroll->show(); 
    }
  }

  //   if(k==Qt::Key_C) {
  //     cropImage(128, 128, 256, 256);
  //   }

  if(k==Qt::Key_D) {
    if(view3dShow==false) {
      view3dShow=true;     
      emit(sendPtrImageToView3D(myimage) ); 
      emit( show3D() );
    }else {
      view3dShow=false;
      emit( hide3D() );
      mainShow=true;
      parentScroll->show();  
    }
  }

  if(k==Qt::Key_F) {
    //if(view3dShow==true) {
    QString filename(saveDialog(QString("(*.eps)"),QString("eps")));      
    emit( save3Dview(filename) );
    //}
  }

  if(k==Qt::Key_Return) reloadCurrentImage();  

  if(k==Qt::Key_L) loadImageInteractive();

  if(k==Qt::Key_M) {
    mainShow=true;
    parentScroll->show();
    //this->raise();
  }

  if(k==Qt::Key_S) saveImageInteractive();

  if(k==Qt::Key_I) invertColor();

  if(k==Qt::Key_H) flipHorizontal();

  if(k==Qt::Key_V) flipVertical();

  if(k==Qt::Key_T) {
    emit( sendPtrImage(myimage) );
    myimage=im.ImTranspose(myimage);
    resizeScreen();
    emit( sendPtrImageKpPrevSet(myimage) );
    emit( sendPtrImageToView3D(myimage) );
    update3dView(myimage);
    repaint();
  }

  if(k==Qt::Key_O) {
    parentScroll->showMaximized();
    QDesktopWidget *desktop = QApplication::desktop();
    int max_w = desktop->width()-64;
    int max_h = desktop->height()-64;
    int w = myimage->width();
    int h = myimage->height();
    float coeffw = ((float)max_w)/((float)(w));
    float coeffh = ((float)max_h)/((float)(h));
    float mincoeff = ((coeffw < coeffh) ? coeffw : coeffh);  
    setZoomFactor( mincoeff);
  }

  if(k==Qt::Key_U) {
    parentScroll->showMaximized();
    QDesktopWidget *desktop = QApplication::desktop();
    int max_w = desktop->width()-64;
    int w = myimage->width();
    float coeffw = ((float)(max_w))/((float)(w));
    setZoomFactor(coeffw);
  }

  if(k==Qt::Key_PageUp) {
    loadPreviousImageInList();

  }

  if(k==Qt::Key_X) {
    show();
  }

  if(k==Qt::Key_PageDown) {
    loadNextImageInList();
  }

  if(k==Qt::Key_End) {
    loadLastImageInList();
  }

  if(k==Qt::Key_Home) {
    loadFirstImageInList();
  }

  if(k==Qt::Key_Escape) {
    restoreImage();
  }

  if(k==Qt::Key_F1) {
    //     if(helpShow==false) {
    helpShow=true;
    emit( showHelp() );
    //     }else {
    //       helpShow=false;
    //       emit( hideHelp() );
    //     }
  }

  if(k==Qt::Key_F2) {
    saveAnnotationImage();
  }


  if(k==Qt::Key_F5) {
    parentScroll->showNormal();
    setZoomFactor(1);
    parentScroll->resize( myimage->width()+4, myimage->height()+4);
    emit( zoomFactorInit() );
  }

  if(k==Qt::Key_Plus) {
    float f = zoomFactor + 0.001*120;
    if( f < 32.0/myimage->width() )
      f = 32.0/myimage->width();
    setZoomFactor( f );
  }

  if(k==Qt::Key_Minus) {
    float f = zoomFactor - 0.001*120;
    if( f < 32.0/myimage->width() )
      f = 32.0/myimage->width();
    setZoomFactor( f );
  }

  if(k==Qt::Key_Up) {
    if(cropAdvanced)
      {
	int crop_inc=1;
	if(ctrlKeyPressed) crop_inc=10;

	displayAdvancedCropCoordinate();
	if(shiftKeyPressed)
	  {
	    selCropStart.setY(selCropStart.y() - crop_inc);
	    selCropStop.setY(selCropStop.y() + crop_inc);
	  }
	else
	  {
	    selCropStart.setY(selCropStart.y() - crop_inc);
	    selCropStop.setY(selCropStop.y() - crop_inc);
	  }
	if(selCropStart.y() < 0) selCropStart.setY(0);
	if(selCropStart.x() < 0) selCropStart.setX(0);
	if(selCropStop.y() < 0) selCropStop.setY(0);
	if(selCropStop.x() < 0) selCropStop.setX(0);
	if(selCropStart.y() >= myimage->height() ) selCropStart.setY(myimage->height() - 1);
	if(selCropStart.x() >= myimage->width() ) selCropStart.setX(myimage->width() - 1);
	if(selCropStop.y() >= myimage->height() ) selCropStart.setY(myimage->height() - 1);
	if(selCropStop.x() >= myimage->width() ) selCropStart.setX(myimage->width() - 1);
	repaint();
      }

    else
      {
	QScrollBar *vbar;  
	vbar = parentScroll->verticalScrollBar();
	vbar->setSliderPosition(vbar->sliderPosition()-10);
      }
  }

  if(k==Qt::Key_Down) {
    if(cropAdvanced)
      {
	int crop_inc=1;
	if(ctrlKeyPressed) crop_inc=10;

	displayAdvancedCropCoordinate();
	if(shiftKeyPressed)
	  {
	    selCropStart.setY(selCropStart.y() + crop_inc);
	    selCropStop.setY(selCropStop.y() - crop_inc);
	  }
	else
	  {
	    selCropStart.setY(selCropStart.y() + crop_inc);
	    selCropStop.setY(selCropStop.y() + crop_inc);
	  }
	if(selCropStart.y() < 0) selCropStart.setY(0);
	if(selCropStart.x() < 0) selCropStart.setX(0);
	if(selCropStop.y() < 0) selCropStop.setY(0);
	if(selCropStop.x() < 0) selCropStop.setX(0);
	if(selCropStart.y() >= myimage->height() ) selCropStart.setY(myimage->height() - 1);
	if(selCropStart.x() >= myimage->width() ) selCropStart.setX(myimage->width() - 1);
	if(selCropStop.y() >= myimage->height() ) selCropStart.setY(myimage->height() - 1);
	if(selCropStop.x() >= myimage->width() ) selCropStart.setX(myimage->width() - 1);
	repaint();
      }
    else
      {
	QScrollBar *vbar;  
	vbar = parentScroll->verticalScrollBar();
	vbar->setSliderPosition(vbar->sliderPosition()+10);
      }
  }

  if(k==Qt::Key_Left) {
    if(cropAdvanced)
      {
	int crop_inc=1;	
	if(ctrlKeyPressed) crop_inc=10;

	displayAdvancedCropCoordinate();
	if(shiftKeyPressed)
	  {
	    selCropStart.setX(selCropStart.x() + crop_inc);
	    selCropStop.setX(selCropStop.x() - crop_inc);
	  }
	else
	  {
	    selCropStart.setX(selCropStart.x() - crop_inc);
	    selCropStop.setX(selCropStop.x() - crop_inc);
	  }
	if(selCropStart.y() < 0) selCropStart.setY(0);
	if(selCropStart.x() < 0) selCropStart.setX(0);
	if(selCropStop.y() < 0) selCropStop.setY(0);
	if(selCropStop.x() < 0) selCropStop.setX(0);
	if(selCropStart.y() >= myimage->height() ) selCropStart.setY(myimage->height() - 1);
	if(selCropStart.x() >= myimage->width() ) selCropStart.setX(myimage->width() - 1);
	if(selCropStop.y() >= myimage->height() ) selCropStart.setY(myimage->height() - 1);
	if(selCropStop.x() >= myimage->width() ) selCropStart.setX(myimage->width() - 1);
	repaint();
      }
    else
      {
	QScrollBar *hbar;  
	hbar = parentScroll->horizontalScrollBar();
	hbar->setSliderPosition(hbar->sliderPosition()-10);
      }
  }

  if(k==Qt::Key_Right) {
    if(cropAdvanced)
      {
	int crop_inc=1;
	if(ctrlKeyPressed) crop_inc=10;

	displayAdvancedCropCoordinate();
	if(shiftKeyPressed)
	  {
	    selCropStart.setX(selCropStart.x() - crop_inc);
	    selCropStop.setX(selCropStop.x() + crop_inc);
	  }
	else
	  {
	    selCropStart.setX(selCropStart.x() + crop_inc);
	    selCropStop.setX(selCropStop.x() + crop_inc);
	  }
	if(selCropStart.y() < 0) selCropStart.setY(0);
	if(selCropStart.x() < 0) selCropStart.setX(0);
	if(selCropStop.y() < 0) selCropStop.setY(0);
	if(selCropStop.x() < 0) selCropStop.setX(0);
	if(selCropStart.y() >= myimage->height() ) selCropStart.setY(myimage->height() - 1);
	if(selCropStart.x() >= myimage->width() ) selCropStart.setX(myimage->width() - 1);
	if(selCropStop.y() >= myimage->height() ) selCropStart.setY(myimage->height() - 1);
	if(selCropStop.x() >= myimage->width() ) selCropStart.setX(myimage->width() - 1);
	repaint();
      }
    else
      {
    	QScrollBar *hbar;  
    	hbar = parentScroll->horizontalScrollBar();
    	hbar->setSliderPosition(hbar->sliderPosition()+10);
      }
  }

  if(k==Qt::Key_Q) emit( closeWindow() );

  if(k==Qt::Key_Control) {
    ctrlKeyPressed=true;
    repaint();
  }

  if(k==Qt::Key_Shift) {
    shiftKeyPressed=true; 
  } 

  if(k==Qt::Key_Space) {
    if(cropAdvanced)
      {
	showSelection = false;
	cropImage(selCropStart.x(),selCropStart.y(),
		  selCropStop.x()-selCropStart.x()+1,selCropStop.y()-selCropStart.y()+1);
	isCrop=true;
	labelPixInfo->hide();
	cropAdvanced = false;
		
      }
  }

  setFocus(Qt::OtherFocusReason);
}


void ImDisplayWidget::keyReleaseEvent(QKeyEvent *event) {
  int k = event->key();

  if(k==Qt::Key_Control) {
    ctrlKeyPressed=false;  
    repaint();
  }
  if(k==Qt::Key_Shift) {
    shiftKeyPressed=false;  
    repaint();
  }


  setFocus(Qt::OtherFocusReason);
}


void ImDisplayWidget::dropEvent(QDropEvent *de) {
  if(de->mimeData()->hasUrls()==true) {
    QList<QUrl>::iterator i;
    QList<QUrl> listurls=de->mimeData()->urls();
    int prevIndexMax=listfile.size()-1;


    for(i=listurls.begin(); i !=listurls.end(); ++i) {
      if(!(i->isEmpty())) {
	QFile f;
	f.setFileName(i->toLocalFile());
	if(f.exists()) {
	  listfile.append(i->toLocalFile());
	}
      }      
    }
    if(prevIndexMax<listfile.size()-1)
      loadImageInList(prevIndexMax+1);
    else
      loadImageInList(listfile.size()-1);

  }

  setFocus(Qt::OtherFocusReason);
}
 
void ImDisplayWidget::dragMoveEvent(QDragMoveEvent *de) {
  de->accept();
  setFocus(Qt::OtherFocusReason);
}

void ImDisplayWidget::dragEnterEvent(QDragEnterEvent *event) {
  event->acceptProposedAction();
  setFocus(Qt::OtherFocusReason);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// PRIVATE SLOTS
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void ImDisplayWidget::fileChanged(const QString &f) {
  if(f==listfile.at(indexfile))
    reloadCurrentImage();
}



/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// PRIVATE METHOD
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void ImDisplayWidget::displayAdvancedCropCoordinate(void) {
  QString infopix;

  infopix.sprintf("P1(%4d,%4d) - P2(%4d,%4d) - Size(%d,%d)",
		  selCropStart.x(), selCropStart.y(),
		  selCropStop.x(),selCropStop.y(),
		  selCropStop.x()-selCropStart.x()-1,
		  selCropStop.y()-selCropStart.y()-1);

  labelPixInfo->setText(infopix);
  labelPixInfo->show();
}

void ImDisplayWidget::displayCoordinate(QPoint *mappedCoordinate, bool displaySaveImage) {
  QString infopix;
  unsigned int pixval;
  unsigned char a,r,g,b,rm,gm,bm;
  int x,y;
  int x_old, y_old;

  x=(int) ((mappedCoordinate->x()-offsetImage.x())/zoomFactor);
  y=(int) ((mappedCoordinate->y()-offsetImage.y())/zoomFactor);

  x_old = selCropStart.x()+x;
  y_old = selCropStart.y()+y;

  pixval=myimage->pixel(x,y);

  a = qAlpha(pixval);
  r = qRed(pixval);
  g = qGreen(pixval);
  b = qBlue(pixval);

  pixval=mySavedImage->pixel(x,y);    
  rm=qRed(pixval);
  gm=qGreen(pixval);
  bm=qBlue(pixval);

  if(isCrop) {
    infopix.sprintf("x:%4d (%4d) y:%4d (%4d) ## (%3d,%3d,%3d) ## zoom=%0.2f",x_old,x,y_old,y,r,g,b,zoomFactor);
  }else{
    if(displaySaveImage) {
      infopix.sprintf("x:%4d y:%4d ## (%3d,%3d,%3d)-(%3d,%3d,%3d) ## zoom=%0.2f",x,y,r,g,b,rm,gm,bm,zoomFactor);
    }else  {
      infopix.sprintf("x:%4d y:%4d ## (%3d,%3d,%3d) ## zoom=%0.2f",x,y,r,g,b,zoomFactor);
    }
  }
      
  labelPixInfo->setText(infopix);
  labelPixInfo->show();
}

void ImDisplayWidget::mapCoordinate(QPoint *p) {
  int xmax, ymax;
   
  xmax=(int) (myimage->width()*zoomFactor)+offsetImage.x()-1;
  ymax=(int) (myimage->height()*zoomFactor)+offsetImage.y()-1;

  if(p->x()<offsetImage.x()) p->setX(offsetImage.x());
  if(p->y()<offsetImage.y()) p->setY(offsetImage.y());

  if(p->x()>xmax) p->setX(xmax);
  if(p->y()>ymax) p->setY(ymax);
}

/*************************************************
Swap to point which describes a rectangle to get
the upper left and the lower right convention
**************************************************/
void ImDisplayWidget::normRectDescPoint(QPoint *p1, QPoint *p2) {
  QPoint tmp1,tmp2;

	
  if(p1->x()<p2->x()) {
    tmp1.setX(p1->x());
    tmp2.setX(p2->x());
  }else {
    tmp1.setX(p2->x());
    tmp2.setX(p1->x());
  }
  
  if(p1->y()<p2->y()) {
    tmp1.setY(p1->y());
    tmp2.setY(p2->y());
  }else {
    tmp1.setY(p2->y());
    tmp2.setY(p1->y());
  }

  *p1=tmp1;
  *p2=tmp2;


}


/*************************************************
 Load Image From a user choosen file
**************************************************/
void ImDisplayWidget::loadImageInteractive(void) {
  QStringList sl;
  QString dir;
  //releaseKeyboard();


  if(listfile.size()!=0) {
    QFileInfo fi(listfile.at(0));
    dir=fi.absoluteFilePath();
  }else {
    dir=QString("/home");
  }

  sl=QFileDialog::getOpenFileNames(this,
				   "Select one or more files to open",
				   dir,
				   "Images (*.jpg *.jpeg *.png *.gif *.pgm *.pnm *.xpm *.bmp *.tiff *.tif)");
  if(sl.isEmpty()==false)
    loadImage(&sl);
    

  //grabKeyboard();
  //hide();
  //show();

}


/*************************************************
 Save Image to a user choosen file
**************************************************/
QString ImDisplayWidget::saveDialog(QString filetype, QString DefaultType) {
  QString filetosave;

  if(savedFileDir.isEmpty()) {
    if(listfile.size()!=0) {
      QFileInfo fi(listfile.at(0));
      savedFileDir=fi.absoluteFilePath();
    }else {
      savedFileDir=QString("/home");
    }
  }

  QFileDialog dialog(this, tr("Save File"),savedFileDir,filetype);

  //releaseKeyboard();
  dialog.setFileMode(QFileDialog::AnyFile);
  dialog.setAcceptMode(QFileDialog::AcceptSave);
  dialog.setConfirmOverwrite(true);
  dialog.setReadOnly(false);
  dialog.setDefaultSuffix( DefaultType );
  

  if (dialog.exec()) {
    QStringList sl = dialog.selectedFiles();
    if(sl.isEmpty()==false) {
      QFileInfo fi(QString(sl.at(0).toLocal8Bit().constData()));
      savedFileDir=fi.absoluteFilePath();
      filetosave=QString(sl.at(0).toLocal8Bit().constData());
    }
  }
  

  //grabKeyboard();
  //setFocus();
  //hide();
  //show();

  return filetosave;
}

/*************************************************
 Save Image to a user choosen file
**************************************************/
void ImDisplayWidget::saveImageInteractive(void) {
  QString filename(saveDialog(QString("(*.jpg *.jpeg *.png *.gif *.pgm *.pnm *.xpm *.bmp *.tiff *.tif)"),
			      QString("png")));

  if(filename.isEmpty()==false) {
    saveImage(filename);
  }
}

/*************************************************
 Update Image 3D View If necessary
**************************************************/
void ImDisplayWidget::update3dView(QImage *img) {
  if(view3dShow==true) 
    emit(sendPtrImageToView3D(img) );
}


/*************************************************
 Update Image 3D View If necessary
**************************************************/
void ImDisplayWidget::resizeScreen() {
  int width,height;

  if(parentScroll->width()<((int) (myimage->width()*zoomFactor))+4) 
    width = ((int) (myimage->width()*zoomFactor))+4;
  else width=parentScroll->width();

  if(parentScroll->height()<((int) (myimage->height()*zoomFactor))+4) 
    height = ((int) (myimage->height()*zoomFactor))+4;
  else height=parentScroll->height();

  parentScroll->resize( width, height);
}

void ImDisplayWidget::checkLabelPixCoordinates(int y) {
  if(y>22)
    labelPixInfo->setGeometry(QRect(2,2,parentScroll->width()-20,22));
  else
    labelPixInfo->setGeometry(QRect(2,parentScroll->height()-60,parentScroll->width()-20,22));
}
