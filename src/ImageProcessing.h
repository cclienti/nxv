#ifndef IMAGEPROCESSING_H
#define IMAGEPROCESSING_H

#define min(x,y) (x<y?x:y)
#define max(x,y) (x<y?y:x)

class QImage;



class ImageProcessing  {


public:

  void ImGammaCorrection(QImage *dest,QImage *src, double factor);
  void ImColorCorrection(QImage *dest,QImage *src, double k);
  void ImNormalize(QImage *);
  void ImHistogram(QImage *, int *, int *, int *);
  void ImHistogramThreshold(QImage *, int, int, int,int, int,int, int,int);
  QImage *ImTranspose(QImage *);

protected:
  
private:
  void ImTransposeColor(QImage *imgdest, QImage *imgsrc);
  void ImTransposeGray(QImage *imgdest, QImage *imgsrc);
  void transpose_8x8_mmx(unsigned char **psrc, unsigned char **pdest, 
			 int fromRow, int fromCol,
			 int toRow, int toCol);
};



#endif
