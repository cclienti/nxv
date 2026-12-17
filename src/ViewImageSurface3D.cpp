#include <QImage>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QSlider>
#include <QFileDialog>
#include <QHideEvent>
#include <QCheckBox>

#include "ViewImageSurface3D.h"
#include "FunctionImage3D.h"
#include "Bar3D.h"


using namespace Qwt3D;



/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Contructor
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
ViewImageSurface3D::ViewImageSurface3D(QWidget *parent)  : QWidget( parent )  {
  grid = new QHBoxLayout(this);
  vlayout = new QVBoxLayout();
  plot = new SurfacePlot();
  checkBoxGrid = new QCheckBox();
  slider = new QSlider();

  fimg3d = new FunctionImage3D(*plot);

  vlayout->addWidget(checkBoxGrid, 0);
  vlayout->addWidget(slider, 1);
  grid->addWidget(plot, 1 );
  grid->addLayout(vlayout,0);

  //checkBoxGrid->setMaximumWidth(32);

  coeffMesh=6;
  slider->setRange(1,32);
  slider->setSliderPosition(coeffMesh);

  //slider->setMaximumWidth(32);


  plot->setTitle("3D Image Display");
  plot->setTitleFont("Arial",12);

  restoreView();

  plot->setCoordinateStyle(FRAME);

  plot->updateGL();

  for (unsigned i=0; i!=plot->coordinates()->axes.size(); i++) {
    plot->coordinates()->axes[i].setMajors(5);
    plot->coordinates()->axes[i].setMinors(4);
  }

  plot->setPlotStyle(FILLED);
  plot->coordinates()->setGridLinesColor(RGBA(0,0,0.5));
  plot->coordinates()->setLineWidth(1);
  plot->coordinates()->setNumberFont("Arial",10);
  plot->coordinates()->adjustNumbers(5);

  connect(slider, SIGNAL(valueChanged(int)), this, SLOT(sliderChanged(int)));
  connect(checkBoxGrid, SIGNAL(stateChanged(int)), this, SLOT(stateGridChanged(int)));

}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Destructor
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
ViewImageSurface3D::~ViewImageSurface3D() {
  //delete fimg3d;

}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// PUBLIC SLOTS
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void ViewImageSurface3D::getPtrImage(QImage *img) {
  imgptr=img;
  fimg3d->setMinZ(0);
  fimg3d->setMaxZ(255);
  plot->setOrtho(true);
  updateGraph( coeffMesh );
//   double x=(double) (img->width());
//   double y=(double) (img->height());

//   if(fimg3d!=NULL) delete fimg3d;

//   fimg3d = new FunctionImage3D(*plot);
//   fimg3d->setMesh(imgptr->width()/coeffMesh,imgptr->height()/coeffMesh);
//   fimg3d->setDomain(-0.05*x,x*1.05,-0.05*y,1.05*y);
//   fimg3d->setImagePointer(img);
//   fimg3d->create();
//   plot->createCoordinateSystem(Triple(-0.05*x,-0.05*y,0), Triple(x*1.05,y*1.05,255));
//   plot->setOrtho(true);
//   plot->updateGL();


}

/* Save View to filename*/
void ViewImageSurface3D::saveView(QString filename) {
  if(filename.isEmpty()==false)
    plot->saveVector(filename,QString("EPS"),VectorWriter::NATIVE,VectorWriter::BSPSORT);
}

void ViewImageSurface3D::restoreView() {
  plot->setRotation(30,0,15+180);
  plot->setZoom(1);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// PROTECTED EVENT
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void ViewImageSurface3D::closeEvent(QCloseEvent *) {
  emit( windowClosed() );
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// PRIVATE SLOTS
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void ViewImageSurface3D::sliderChanged(int val) {
  updateGraph(val);
}


void ViewImageSurface3D::stateGridChanged( int ) {
  updateGraph(coeffMesh+1);
  updateGraph(coeffMesh-1);
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// PRIVATE
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void ViewImageSurface3D::updateGraph( int nbmesh ) {
  double x=(double) (imgptr->width());
  double y=(double) (imgptr->height());

  coeffMesh=nbmesh;
//   if(fimg3d!=NULL) delete fimg3d;

//   fimg3d = new FunctionImage3D(*plot);
  fimg3d->setImagePointer(imgptr);
  fimg3d->setMesh(imgptr->width()/coeffMesh,imgptr->height()/coeffMesh);
  //  fimg3d->setDomain(-0.05*x,x*1.05,-0.05*y,1.05*y);
  fimg3d->setDomain(0,x,0,y);
  fimg3d->create();

  if(checkBoxGrid->checkState()==Qt::Unchecked) {
    plot->setPlotStyle(FILLED);
  }else if(checkBoxGrid->checkState()) {
    plot->setPlotStyle(FILLEDMESH);
  }
  plot->setOrtho(true);
  plot->createCoordinateSystem(Triple(0,0,0), Triple(x,y,255));
  plot->updateGL();
}
