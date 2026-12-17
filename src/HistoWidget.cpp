#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QGroupBox>
#include <QDial>
#include <QPalette>
#include <QPainter>
#include <QImage>
#include <QSpinBox>
#include <QPushButton>
#include <QDebug>
#include <vector>
#include <algorithm>

#include "HistoWidget.h"
#include "ColorTableZone.h"
#include "HistogramDisplay.h"

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Contructor
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
HistoWidget::HistoWidget( QWidget *parent ) : QWidget( parent ) {
	
  hlayout = new QHBoxLayout(this);
  vlayoutColor = new QVBoxLayout();
  vlayoutHisto = new QVBoxLayout();

  sliderLayout = new QGridLayout();
  colorTableLayout = new QGridLayout();
  buttonLayout = new QGridLayout();
  channelRLayout = new QGridLayout();
  channelGLayout = new QGridLayout();
  channelBLayout = new QGridLayout();
  thresholdLayout = new QGridLayout();


  hdR = new HistogramDisplay(groupChannelR);
  hdG = new HistogramDisplay(groupChannelG);
  hdB = new HistogramDisplay(groupChannelB);

  ctz = new ColorTableZone();

  groupColorTable = new QGroupBox(tr("Color Table"));
  groupRGBslider = new QGroupBox(tr("RGB Color"));
  groupButton = new QGroupBox(tr("Color Transform"));
  groupChannelR = new QGroupBox(tr("Red Channel"));
  groupChannelG = new QGroupBox(tr("Green Channel"));
  groupChannelB = new QGroupBox(tr("Blue Channel"));
  groupThreshold = new QGroupBox(tr("Histogram Threshold"));

  bNormHisto = new QPushButton(tr("Norm"));
  bShuffleGray = new QPushButton(tr("Shuffle Gray"));
  bReset = new QPushButton(tr("Reset Suffle"));
  bShuffleColor = new QPushButton(tr("Suffle RGB"));
  bApplyTh = new QPushButton(tr("Apply"));

  labelGamma = new QLabel("Gamma = 1.00");
  sliderGamma = new QDial();

  labelColorCorrection = new QLabel("Color = 1.00");
  sliderColorCorrection = new QDial();

  sliderR = new QDial();
  sliderG = new QDial();
  sliderB = new QDial();

  labelValR = new QLabel("R : 000");
  labelValG = new QLabel("G : 000");
  labelValB = new QLabel("B : 000");

  labelInHisto = new QLabel("In Selection = KEEP");
  labelOutHisto = new QLabel("Out Selelection = 0");

  spinIn = new QDial();
  spinOut = new QDial();

  hlayout->insertLayout(0, vlayoutColor,0);
  hlayout->insertLayout(1, vlayoutHisto,1);

  vlayoutColor->addWidget(groupColorTable, 1);
  vlayoutColor->addWidget(groupRGBslider, 0);
  vlayoutColor->addWidget(groupButton,0);
  vlayoutColor->addWidget(groupThreshold,0);
  //vlayoutColor->addSpacing(10);

  vlayoutHisto->addWidget(groupChannelR,0);
  vlayoutHisto->addWidget(groupChannelG,0);
  vlayoutHisto->addWidget(groupChannelB,0);

  buttonLayout->addWidget(bShuffleGray,0,1);
  buttonLayout->addWidget(bReset,0,0);
  buttonLayout->addWidget(bShuffleColor,1,1);
  buttonLayout->addWidget(bNormHisto,1,0);
  buttonLayout->addWidget(labelGamma,2,0);
  buttonLayout->addWidget(sliderGamma,2,1);
  buttonLayout->addWidget(labelColorCorrection,3,0);
  buttonLayout->addWidget(sliderColorCorrection,3,1);
  

  sliderLayout->addWidget(sliderR,0,0);
  sliderLayout->addWidget(sliderG,0,1);
  sliderLayout->addWidget(sliderB,0,2);
  sliderLayout->addWidget(labelValR,1,0);
  sliderLayout->addWidget(labelValG,1,1);
  sliderLayout->addWidget(labelValB,1,2);

  colorTableLayout->addWidget(ctz,0,0);

  channelRLayout->addWidget(hdR,0,0);
  channelGLayout->addWidget(hdG,0,0);
  channelBLayout->addWidget(hdB,0,0);

  thresholdLayout->addWidget(labelInHisto,0,0);
  thresholdLayout->addWidget(spinIn,0,1);  
  thresholdLayout->addWidget(labelOutHisto,1,0);
  thresholdLayout->addWidget(spinOut,1,1);  
  thresholdLayout->addWidget(bApplyTh,2,0,1,0);

  groupColorTable->setLayout(colorTableLayout);
  groupColorTable->setMinimumWidth(215);
  groupColorTable->setMaximumWidth(215);
  groupColorTable->setMinimumHeight(240);
  groupColorTable->setMaximumHeight(240);

  groupRGBslider->setLayout(sliderLayout);
  groupRGBslider->setMinimumWidth(215);
  groupRGBslider->setMaximumWidth(215);

  groupButton->setLayout(buttonLayout);
  groupButton->setMinimumWidth(215);
  groupButton->setMaximumWidth(215);
  
  groupThreshold->setLayout(thresholdLayout);
  groupThreshold->setMinimumWidth(215);
  groupThreshold->setMaximumWidth(215);

  groupChannelR->setLayout(channelRLayout);
  groupChannelG->setLayout(channelGLayout);
  groupChannelB->setLayout(channelBLayout);


  sliderGamma->setMinimum(0);
  sliderGamma->setMaximum(400);
  sliderGamma->setValue(100);
 
  sliderColorCorrection->setMinimum(0);
  sliderColorCorrection->setMaximum(400);
  sliderColorCorrection->setValue(100);
 
  sliderR->setRange(0,255);
  sliderG->setRange(0,255);
  sliderB->setRange(0,255);

  sliderR->setSingleStep(1);
  sliderG->setSingleStep(1);
  sliderB->setSingleStep(1);

  sliderR->setMaximumWidth(50);
  sliderG->setMaximumWidth(50);
  sliderB->setMaximumWidth(50);

//   spinIn->setMaximum(255);
//   spinIn->setMinimum(-1);
//   spinOut->setMaximum(255);
//   spinOut->setMinimum(-1);


  spinIn->setRange(-1,255);
  spinOut->setRange(-1,255);
  spinIn->setValue(-1);
  spinOut->setValue(0);
  spinIn->setMaximumWidth(50);
  spinOut->setMaximumWidth(50);

  connect(sliderGamma, SIGNAL(sliderMoved(int)), this, SLOT(gammaChangeValue(int)));
  connect(sliderColorCorrection, SIGNAL(sliderMoved(int)), this, SLOT(colorCorrectionChangeValue(int)));

  connect(sliderR, SIGNAL(valueChanged(int)), this, SLOT(sliderRChangeValue(int)));
  connect(sliderG, SIGNAL(valueChanged(int)), this, SLOT(sliderGChangeValue(int)));
  connect(sliderB, SIGNAL(valueChanged(int)), this, SLOT(sliderBChangeValue(int)));

  connect(spinIn, SIGNAL(valueChanged(int)), this, SLOT(spinInChangeValue(int)));
  connect(spinOut, SIGNAL(valueChanged(int)), this, SLOT(spinOutChangeValue(int)));
  
  connect(ctz, SIGNAL(colorValueSelected(QRgb)), this, SLOT(sliderAllChangeValue(QRgb)));
  
  connect(bNormHisto, SIGNAL(clicked()), this, SLOT(bNormHistoClicked(void)));
  connect(bShuffleGray, SIGNAL(clicked()), this, SLOT(bShuffleGrayClicked(void)));  
  connect(bReset, SIGNAL(clicked()), this, SLOT(bResetClicked(void)));  
  connect(bShuffleColor, SIGNAL(clicked()), this, SLOT(bShuffleColorClicked(void)));  
  connect(bApplyTh, SIGNAL(clicked()), this, SLOT(bApplyThClicked(void)));

  connect(hdR, SIGNAL(thresholdMinChanged(uchar)), this, SLOT(thresholdRMinChanged(uchar)));
  connect(hdG, SIGNAL(thresholdMinChanged(uchar)), this, SLOT(thresholdGMinChanged(uchar)));
  connect(hdB, SIGNAL(thresholdMinChanged(uchar)), this, SLOT(thresholdBMinChanged(uchar)));
  connect(hdR, SIGNAL(thresholdMaxChanged(uchar)), this, SLOT(thresholdRMaxChanged(uchar)));
  connect(hdG, SIGNAL(thresholdMaxChanged(uchar)), this, SLOT(thresholdGMaxChanged(uchar)));
  connect(hdB, SIGNAL(thresholdMaxChanged(uchar)), this, SLOT(thresholdBMaxChanged(uchar)));

  imgSavGamma = NULL;
  imgSavColor = NULL;
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Destructor
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
HistoWidget::~HistoWidget() {
  delete groupColorTable;
  delete groupRGBslider;
  delete channelRLayout;
  delete channelGLayout;
  delete channelBLayout;
  delete groupChannelR;
  delete groupChannelG;
  delete groupChannelB;
  delete hdR;
  delete hdG;
  delete hdB;
  delete vlayoutColor;
  delete vlayoutHisto;
  delete hlayout;
  delete ctz;
  delete colorTableLayout;
  delete groupButton;
  delete buttonLayout;
  delete sliderLayout;
  delete sliderR;
  delete sliderG;
  delete sliderB;
  delete labelValR;
  delete labelValG;
  delete labelValB;
  delete bShuffleGray;
  delete bShuffleColor;
  delete bNormHisto;
  delete sliderGamma;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// PUBLIC SLOTS
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/* get a new image pointer and init the color table*/
void HistoWidget::getPtrImage(QImage *img) {
  imgptr=img;

  saveGammaCurrentImgptr();

  dialRestore();

  if(img->depth()==8) {
    ctz->setColorTable(img->colorTable(),histoR);
  }  
  updateHistogramView();

}


/* get a new image pointer and apply the previous color table on it*/
void HistoWidget::getPtrImageKpPrevClrTbl(QImage* img) {
  if(ctz->colorTable().size()==0) {
    getPtrImage(img);
    return;
  }

  imgptr=img;  

  saveGammaCurrentImgptr();

  dialRestore();

  if(img->depth()==8) {
    img->setColorTable(ctz->colorTable());  
  }

  updateHistogramView();  
}

void HistoWidget::selectColorInColorTable(int c) {
  ctz->selectGrayInColorTable(c);
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// PROTECTED
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void HistoWidget::closeEvent(QCloseEvent *) {
  //qDebug("Close Event");
  emit( windowClosed() );
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// PRIVATE SLOTS
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void HistoWidget::gammaChangeValue(int val) {
  QString t;
  double factor = ((float) (val))/100.0f;

  t.sprintf("Gamma = %0.2lf",factor);
  labelGamma->setText(t);

  im.ImGammaCorrection(imgptr, imgSavGamma, factor);

  updateHistogramView();
  emit( imageChanged() );
  saveColorCurrentImgptr();
}

void HistoWidget::colorCorrectionChangeValue(int val) {
  QString t;
  double factor = ((float) (val))/100.0f;

  t.sprintf("Color = %0.2lf",factor);
  labelColorCorrection->setText(t);


  im.ImColorCorrection(imgptr, imgSavColor, factor);

  updateHistogramView();
  emit( imageChanged() );
  saveGammaCurrentImgptr();
}

void HistoWidget::sliderRChangeValue(int val) {
  QString t;
  t.sprintf("R : %3d",val);
  labelValR->setText(t);

  ctz->updateSelectedColorsWith(sliderR->value(), 
				sliderG->value(), 
				sliderB->value());
  imgptr->setColorTable(ctz->colorTable());
  emit( imageChanged() );
}

void HistoWidget::sliderGChangeValue(int val) {
  QString t;
  t.sprintf("G : %3d",val);
  labelValG->setText(t);
  ctz->updateSelectedColorsWith(sliderR->value(), 
				sliderG->value(), 
				sliderB->value());
  imgptr->setColorTable(ctz->colorTable());
  emit( imageChanged() );
}

void HistoWidget::sliderBChangeValue(int val) {
  QString t;
  t.sprintf("B : %3d",val);
  labelValB->setText(t);
  ctz->updateSelectedColorsWith(sliderR->value(), 
				sliderG->value(), 
				sliderB->value());
  imgptr->setColorTable(ctz->colorTable());
  emit( imageChanged() );
}

void HistoWidget::sliderAllChangeValue(QRgb color) {
  unsigned int a,r,g,b;
  a = qAlpha(color);
  r = qRed(color);
  g = qGreen(color);
  b = qBlue(color);
  
  sliderR->setValue(r);
  sliderG->setValue(g);
  sliderB->setValue(b);
  ctz->updateSelectedColorsWith(sliderR->value(), 
				sliderG->value(), 
				sliderB->value());
  imgptr->setColorTable(ctz->colorTable());
  emit( imageChanged() );
}

void HistoWidget::spinInChangeValue(int val) {
  QString t;
  if(val==-1)
    t.sprintf("In Selection = KEEP");
  else
    t.sprintf("In Selection = %3d",val);
    
  labelInHisto->setText(t);
}

void HistoWidget::spinOutChangeValue(int val) {
  QString t;
  if(val==-1)
    t.sprintf("Out Selection = KEEP");
  else
    t.sprintf("Out Selection = %3d",val);
  labelOutHisto->setText(t);
}


void HistoWidget::bNormHistoClicked(void) {
  QVector<QRgb> table;
  im.ImNormalize(imgptr);
  updateHistogramView();
  table = imgptr->colorTable();
  ctz->setColorTable(table,histoR);
  emit( imageChanged() );  
  saveGammaCurrentImgptr();
  saveColorCurrentImgptr();
}

void HistoWidget::bShuffleGrayClicked(void) {
  QVector<QRgb> table;
  table = imgptr->colorTable();

  for(int i=0; i<table.size() ; i++) {
    table[i] = qRgb(i,i,i);
  }
  std::random_shuffle(table.begin(),table.end());
  ctz->setColorTable(table,histoR);
  imgptr->setColorTable(table);
  emit( imageChanged() );
  saveGammaCurrentImgptr();
  saveColorCurrentImgptr();
}

void HistoWidget::bResetClicked(void) {
  QVector<QRgb> table;
  table = imgptr->colorTable();

  for(int i=0; i<table.size() ; i++) {
    table[i] = qRgb(i,i,i);
  }
  ctz->setColorTable(table,histoR);
  imgptr->setColorTable(table);
  emit( imageChanged() );
  saveGammaCurrentImgptr();
  saveColorCurrentImgptr();
}

void HistoWidget::bShuffleColorClicked(void) {
  QVector<QRgb> table;
  table = imgptr->colorTable();

  if(table.size()>0) {
    QVector<QRgb> newtable(table.size());
    for(int i=0; i<table.size() ; i++) {
      qsrand(qrand());
      unsigned int a,r,g,b;
      a = qAlpha(table[i]);
      r = qRed(table[i]);
      g = qGreen(table[i]);
      b = qBlue(table[i]);
      r=(qrand())%256;
      g=(qrand())%256;
      b=(qrand())%256;
      newtable[i]=qRgba(r,g,b,a);
    }
    ctz->setColorTable(newtable,histoR);
    imgptr->setColorTable(newtable);
    emit( imageChanged() );
  }
  saveGammaCurrentImgptr();
  saveColorCurrentImgptr();
}

void HistoWidget::bApplyThClicked(void) {
  im.ImHistogramThreshold(imgptr,
			  spinIn->value(),
			  spinOut->value(),
			  hdR->thresholdMin(),
			  hdR->thresholdMax(), 
			  hdG->thresholdMin(),
			  hdG->thresholdMax(), 
			  hdB->thresholdMin(),
			  hdB->thresholdMax());
  emit( imageChanged() );
  updateHistogramView();
  saveGammaCurrentImgptr();
  saveColorCurrentImgptr();
}



void HistoWidget::thresholdRMinChanged(uchar value) {
  if(imgptr->depth()==8) {
    hdB->setThresholdMin(value);
    hdG->setThresholdMin(value);
  }
}

void HistoWidget::thresholdGMinChanged(uchar value) {
  if(imgptr->depth()==8) {
    hdR->setThresholdMin(value);
    hdB->setThresholdMin(value);
  }
}

void HistoWidget::thresholdBMinChanged(uchar value) {
  if(imgptr->depth()==8) {
    hdR->setThresholdMin(value);
    hdG->setThresholdMin(value);
  }
}

void HistoWidget::thresholdRMaxChanged(uchar value) {
  if(imgptr->depth()==8) {
    hdB->setThresholdMax(value);
    hdG->setThresholdMax(value);
  }
}

void HistoWidget::thresholdGMaxChanged(uchar value) {
  if(imgptr->depth()==8) {
    hdR->setThresholdMax(value);
    hdB->setThresholdMax(value);
  }
}

void HistoWidget::thresholdBMaxChanged(uchar value) {
  if(imgptr->depth()==8) {
    hdR->setThresholdMax(value);
    hdG->setThresholdMax(value);
  }
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// PRIVATE METHOD
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void HistoWidget::updateHistogramView() {
  im.ImHistogram(imgptr,histoR,histoG,histoB);
  hdR->setValues(histoR);
  hdG->setValues(histoG);
  hdB->setValues(histoB);
  ctz->updateColorPresent(histoR);
  
}


void HistoWidget::dialRestore() {
  sliderGamma->setValue(100);
  labelGamma->setText(QString("Gamma = 1.00"));

  sliderColorCorrection->setValue(100);
  labelColorCorrection->setText(QString("Color = 1.00"));

}


void HistoWidget::saveGammaCurrentImgptr() {
  if(imgSavGamma != NULL)
    delete imgSavGamma;

  imgSavGamma = new QImage(*imgptr);
  
}


void HistoWidget::saveColorCurrentImgptr() {
  if(imgSavColor != NULL)
    delete imgSavColor;

  imgSavColor = new QImage(*imgptr);
  
}
