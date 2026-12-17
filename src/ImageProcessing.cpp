#include <QImage>
#include <QVector>
#include <math.h>
#include "ImageProcessing.h"



/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// PUBLIC METHOD
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void ImageProcessing::ImGammaCorrection(QImage *dest, QImage *src,double factor) {
  QRgb *dataRgbSrc,*dataRgbDest;
  double val,valR,valG,valB;
  unsigned char *dataDest,*dataSrc;

  if(src->depth()!=dest->depth()) return;

  if(src->depth()==8) {
    for(int i=0 ; i<src->height() ; i++) {

      dataSrc = src->scanLine(i);
      dataDest = dest->scanLine(i);

      for(int j=0 ; j<src->width() ; j++) {
	val = (double) (dataSrc[j]) / 255.0f;
	val = pow(val,1/factor);
	val = (val<0) ? 0 : val;
	val = (val>1) ? 1 : val;
	dataDest[j] = (unsigned char) (val*255.0f);
      }
    }

  }else if(src->depth()==32) {

    for(int i=0 ; i<src->height() ; i++) {
      dataSrc=src->scanLine(i);
      dataRgbSrc=(QRgb*) dataSrc;

      dataDest=dest->scanLine(i);
      dataRgbDest=(QRgb*) dataDest;


      for(int j=0 ; j<src->width() ; j++) {
	valR = (double) (qRed(dataRgbSrc[j])) / 255.0f;
	valR = pow(valR,1/factor);
	valR = (valR<0) ? 0 : valR;
	valR = (valR>1) ? 1 : valR;

	valG = (double) (qGreen(dataRgbSrc[j])) / 255.0f;
	valG = pow(valG,1/factor);
	valG = (valG<0) ? 0 : valG;
	valG = (valG>1) ? 1 : valG;

	valB = (double) (qBlue(dataRgbSrc[j])) / 255.0f;
	valB = pow(valB,1/factor);
	valB = (valB<0) ? 0 : valB;
	valB = (valB>1) ? 1 : valB;

	dataRgbDest[j]=qRgb((unsigned char) (valR*255.0f),
			    (unsigned char) (valG*255.0f),
			    (unsigned char) (valB*255.0f));
      }
    }    


  }
}





void ImageProcessing::ImColorCorrection(QImage *dest, QImage *src, double k) {
  QRgb *dataRgbSrc, *dataRgbDest;
  unsigned char R,G,B;
  double fR,fG,fB,fRsat,fGsat,fBsat;
  unsigned char *dataSrc;  
  unsigned char *dataDest;  

  if(src->depth()!=dest->depth()) return;


  if(src->depth()==32) {

    for(int i=0 ; i<src->height() ; i++) {
      dataSrc=src->scanLine(i);
      dataRgbSrc=(QRgb*) dataSrc;

      dataDest=dest->scanLine(i);
      dataRgbDest=(QRgb*) dataDest;

      for(int j=0 ; j<src->width() ; j++) {
	fR = (double) qRed(dataRgbSrc[j]);
	fG = (double) qGreen(dataRgbSrc[j]);
	fB = (double) qBlue(dataRgbSrc[j]);

	fRsat = fR*(0.299+0.701*k) + fG*(0.587*(1-k))   + fB*(0.114*(1-k));
	fGsat = fR*(0.299*(1-k))   + fG*(0.587+0.413*k) + fB*(0.114*(1-k));
	fBsat = fR*(0.299*(1-k))   + fG*(0.587*(1-k))   + fB*(0.114+0.886*k);

	if(fRsat<0) fRsat=0;
	if(fGsat<0) fGsat=0;
	if(fBsat<0) fBsat=0;

	if(fRsat>255) fRsat=255;
	if(fGsat>255) fGsat=255;
	if(fBsat>255) fBsat=255;

	R = (unsigned char) (fRsat);
	G = (unsigned char) (fGsat);
	B = (unsigned char) (fBsat);

	dataRgbDest[j]=qRgb(R,G,B);
      }
    }    
  }
}







void ImageProcessing::ImNormalize(QImage *img) {
  int minR=255;
  int maxR=0;
  QRgb *dataRgb;
  unsigned char *data;

  if(img->depth()==8) {
    for(int i=0 ; i<img->height() ; i++) {
      data=img->scanLine(i);
      for(int j=0 ; j<img->width() ; j++) {
	minR=min(minR,data[j]);
	maxR=max(maxR,data[j]);
      }
    }
   
    maxR-=minR;
    if(maxR!=0) {
      for(int i=0 ; i<img->height() ; i++) {
	data=img->scanLine(i);
	for(int j=0 ; j<img->width() ; j++) {
	  data[j]=((data[j]-minR)*255)/(maxR);
	}
      }
    }
    
  }else if(img->depth()==32) {
    int minR,minG,minB;
    int maxR,maxG,maxB;
    int tmpR,tmpG,tmpB;

    maxR=maxG=maxB=0;
    minR=minG=minB=255;

    for(int i=0 ; i<img->height() ; i++) {
      data=img->scanLine(i);
      dataRgb=(QRgb*) data;
      for(int j=0 ; j<img->width() ; j++) {
	minR=min(qRed(dataRgb[j]),minR);
	minG=min(qGreen(dataRgb[j]),minG);
	minB=min(qBlue(dataRgb[j]),minB);
	maxR=max(qRed(dataRgb[j]),maxR);
	maxG=max(qGreen(dataRgb[j]),maxG);
	maxB=max(qBlue(dataRgb[j]),maxB);

      }
    }    
    maxR-=minR;
    maxG-=minG;
    maxB-=minB;    
    for(int i=0 ; i<img->height() ; i++) {
      data=img->scanLine(i);
      dataRgb=(QRgb*) data;
      for(int j=0 ; j<img->width() ; j++) {

	if(maxR>0) tmpR=((qRed(dataRgb[j])-minR)*255)/(maxR);
	else tmpR=0;
	if(maxG>0) tmpG=((qGreen(dataRgb[j])-minG)*255)/(maxG);
	else tmpG=0;
	if(maxB>0) tmpB=((qBlue(dataRgb[j])-minB)*255)/(maxB);
	else tmpB=0;

	dataRgb[j]=qRgb(tmpR,tmpG,tmpB);

      }
    }
    
   
  }
      

}

void ImageProcessing::ImHistogram(QImage *img, int *histoR, int *histoG, int *histoB) {
  int maxR=0, maxG=0, maxB=0;
  int indiceR,indiceG,indiceB;

  unsigned char *data;
  QRgb *dataRgb;

  for(int i=0;i<256;i++) {
    histoR[i]=0;
    histoG[i]=0;
    histoB[i]=0;
  }

  if(img->depth()==8) {
    for(int i=0 ; i<img->height() ; i++) {
      data=img->scanLine(i);
      for(int j=0 ; j<img->width() ; j++) {
	indiceR=data[j];
	histoR[indiceR]++;
	histoG[indiceR]++;
	histoB[indiceR]++;
	maxR=max(maxR,histoR[indiceR]);
	maxG=max(maxG,histoG[indiceR]);
	maxB=max(maxB,histoB[indiceR]);
      }
    }
    
  }else if(img->depth()==32) {
    for(int i=0 ; i<img->height() ; i++) {
      data=img->scanLine(i);
      dataRgb=(QRgb*) data;
      for(int j=0 ; j<img->width() ; j++) {
	indiceR=qRed(dataRgb[j]);
	indiceG=qGreen(dataRgb[j]);
	indiceB=qBlue(dataRgb[j]);
	histoR[indiceR]++;
	histoG[indiceG]++;
	histoB[indiceB]++;
	maxR=max(maxR,histoR[indiceR]);
	maxG=max(maxG,histoG[indiceG]);
	maxB=max(maxB,histoB[indiceB]);
     }
    }
  }
      
  histoR[256]=maxR;
  histoG[256]=maxG;
  histoB[256]=maxB;

}


void ImageProcessing::ImHistogramThreshold(QImage *img, int inValue, int outValue, int thMinR, int thMaxR, 
					   int thMinG, int thMaxG, int thMinB, int thMaxB) {

  
  int numberPixel=img->height()*img->width();
  unsigned char *data=img->bits();
  

  if(img->depth()==8) {
    uchar valpix;

    for(int i=0 ; i<numberPixel ; i++) {
      valpix=data[i];
      
      if(thMaxR>=thMinR) {
	if((valpix<=thMaxR)&&(valpix>=thMinR)) {
	  if(inValue!=-1) data[i]=inValue;
	}else{
	  if(outValue!=-1) data[i]=outValue;
	}
      }else {
	if((valpix<=thMaxR) || (valpix>=thMinR)) {
	  if(inValue!=-1) data[i]=inValue;
	}else{
	  if(outValue!=-1) data[i]=outValue;
	}
      }
	

    }
    
    
  }else if(img->depth()==32) {
    uchar valpixR, valpixG, valpixB;

    for(int i=0 ; i<numberPixel*4 ; i+=4) {
       
      valpixR=data[i+2];
      valpixG=data[i+1];
      valpixB=data[i];
      
      if(thMaxR>=thMinR) {
	if((valpixR<=thMaxR)&&(valpixR>=thMinR)) {
	  if(inValue!=-1) data[i+2]=inValue;
	}else{
	  if(outValue!=-1) data[i+2]=outValue;
	}
      }else {
	if((valpixR<=thMaxR) || (valpixR>=thMinR)) {
	  if(inValue!=-1) data[i+2]=inValue;
	}else{
	  if(outValue!=-1) data[i+2]=outValue;
	}
      }

     if(thMaxG>=thMinG) {
	if((valpixG<=thMaxG)&&(valpixG>=thMinG)) {
	  if(inValue!=-1) data[i+1]=inValue;
	}else{
	  if(outValue!=-1) data[i+1]=outValue;
	}
      }else {
	if((valpixG<=thMaxG) || (valpixG>=thMinG)) {
	  if(inValue!=-1) data[i+1]=inValue;
	}else{
	  if(outValue!=-1) data[i+1]=outValue;
	}
      }

     if(thMaxB>=thMinB) {
	if((valpixB<=thMaxB)&&(valpixB>=thMinB)) {
	  if(inValue!=-1) data[i]=inValue;
	}else{
	  if(outValue!=-1) data[i]=outValue;
	}
      }else {
	if((valpixB<=thMaxB) || (valpixB>=thMinB)) {
	  if(inValue!=-1) data[i]=inValue;
	}else{
	  if(outValue!=-1) data[i]=outValue;
	}
      }

	

    }
  
  }

}




QImage *ImageProcessing::ImTranspose(QImage *img) {
  QImage *imgdest = new QImage(img->height(),img->width(),img->format());
  
  if(img->depth()==8) {
    ImTransposeGray(imgdest, img);
  }else {
    ImTransposeColor(imgdest, img);
  }
  return imgdest;

}



/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// PRIVATE METHOD
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////

void ImageProcessing::ImTransposeGray(QImage *imgdest, QImage *imgsrc) {
  unsigned char **psrc;
  unsigned char **pdest;

  psrc = new unsigned char* [imgsrc->height()];
  pdest = new unsigned char* [imgdest->height()];

  for(int i=0 ; i<imgsrc->height() ; i++)
    psrc[i] = imgsrc->scanLine(i);

  for(int i=0 ; i<imgdest->height() ; i++)
    pdest[i] = imgdest->scanLine(i); 

  for(int i=0 ; i<imgsrc->height() ; i++) {
    for(int j=0 ; j<imgsrc->width() ; j++) {
      pdest[j][i]=psrc[i][j];
    }
  }    

  delete [] psrc;
  delete [] pdest;

}

void ImageProcessing::ImTransposeColor(QImage *imgdest, QImage *imgsrc) {
  QRgb **psrc;
  QRgb **pdest;

  psrc = new QRgb* [imgsrc->height()];
  pdest = new QRgb* [imgdest->height()];

  for(int i=0 ; i<imgsrc->height() ; i++)
    psrc[i] = (QRgb*) imgsrc->scanLine(i);

  for(int i=0 ; i<imgdest->height() ; i++)
    pdest[i] = (QRgb*) imgdest->scanLine(i); 

  for(int i=0 ; i<imgsrc->height() ; i++) {
    for(int j=0 ; j<imgsrc->width() ; j++) {
      pdest[j][i]=psrc[i][j];
    }
  }    

  delete [] psrc;
  delete [] pdest;

}
