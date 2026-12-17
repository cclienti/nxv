#include <QImage>
#include "FunctionImage3D.h"

#include <stdio.h>

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Contructor
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
FunctionImage3D::FunctionImage3D(SurfacePlot& pw) : Function(pw) {
  img=NULL;
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// PUBLIC METHOD
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void FunctionImage3D::setImagePointer( QImage * imgpointer) {
  img=imgpointer;
}

double FunctionImage3D::operator()(double x, double y) {
  int xx=img->width()-((int) (x));
  int yy=((int) (y));
  QRgb *dataRgb;
  unsigned char *data;


  if(img==NULL) return 0;
  else {
    
    //if((xx>=0) && (xx<img->width()) && (yy>=0) && (yy<img->height())) 

    if(xx<0) xx=0;
    if(xx>=img->width()) xx=img->width()-1;
    if(yy<0) yy=0;
    if(yy>=img->height()) yy=img->height()-1;

    data=img->scanLine(yy);
    dataRgb=(QRgb*) data;
      
    if(img->depth()==8) {
      return ((double) (data[xx]));
    }else if(img->depth()==32){
      double r,g,b;
      r=(double) (qRed(dataRgb[xx]));
      g=(double) (qGreen(dataRgb[xx]));
      b=(double) (qBlue(dataRgb[xx]));
      return (r+g+b)/3;
    }else return 0;

      

  }
}


