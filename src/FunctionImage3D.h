#ifndef FUNCTIONIMAGE3D_H
#define FUNCTIONIMAGE3D_H

#include <qwtplot3d-qt4/qwt3d_function.h>
#include <qwtplot3d-qt4/qwt3d_surfaceplot.h>


using namespace Qwt3D;

class FunctionImage3D : public Function {

public:

  FunctionImage3D(SurfacePlot& pw);

  void setImagePointer( QImage * );
  double operator()(double, double);

private:
  QImage *img;
};


#endif
