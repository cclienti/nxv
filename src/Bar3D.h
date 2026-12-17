#ifndef BAR3D_H
#define BAR3D_H

#include <qwtplot3d-qt4/qwt3d_plot.h>

using namespace Qwt3D;

class Bar3D : public VertexEnrichment {

public:
  Bar3D();
  Bar3D(double rad, double level);

  Enrichment* clone() const {return new Bar3D(*this);}

  void configure(double rad, double level);
  void drawBegin();
  void drawEnd();
  void draw(Qwt3D::Triple const&);

private:
  double level_, radius_;
  double diag_;

};

#endif
