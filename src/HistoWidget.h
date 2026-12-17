#ifndef HISTOWIDGET_H
#define HISTOWIDGET_H

#include <QWidget>
#include "ImageProcessing.h"


class QLabel;
class QGridLayout;
class QHBoxLayout;
class QVBoxLayout;
class QGroupBox;
class QDial;
class QPalette;
class ColorTableZone;
class QPushButton;
class QImage;
class HistogramDisplay;
class QSpinBox;

class HistoWidget : public QWidget {
  Q_OBJECT
	
public:
	HistoWidget(QWidget *parent=0);
	~HistoWidget();

public slots:
	void getPtrImage(QImage*);
	void getPtrImageKpPrevClrTbl(QImage*);
	void selectColorInColorTable(int);

signals:
	void imageChanged();
	void windowClosed();

protected:
	void closeEvent(QCloseEvent *event);

private:
	QImage *imgptr;
	QImage *imgSavGamma;
	QImage *imgSavColor;

	ImageProcessing im;

	HistogramDisplay *hdR;
	HistogramDisplay *hdG;
	HistogramDisplay *hdB;
	ColorTableZone *ctz;

	QHBoxLayout *hlayout;
	QVBoxLayout *vlayoutColor;
	QVBoxLayout *vlayoutHisto;
	QGridLayout *colorTableLayout;
	QGridLayout *buttonLayout;
	QGridLayout *sliderLayout;
	QGridLayout *channelRLayout;
	QGridLayout *channelGLayout;
	QGridLayout *channelBLayout;
	QGridLayout *thresholdLayout;

	QGroupBox *groupColorTable;
	QGroupBox *groupRGBslider;
	QGroupBox *groupButton;
	QGroupBox *groupChannelR;
	QGroupBox *groupChannelG;
	QGroupBox *groupChannelB;
	QGroupBox *groupThreshold;

	QLabel *labelGamma;
	QDial *sliderGamma;

	QLabel *labelColorCorrection;
	QDial *sliderColorCorrection;

	QDial *sliderR,*sliderG,*sliderB;
	QLabel *labelValR, *labelValG, *labelValB;
	QLabel *labelInHisto, *labelOutHisto;
	QDial *spinIn, *spinOut;
	QPushButton *bShuffleGray, *bNormHisto;   
	QPushButton *bShuffleColor, *bReset;
	QPushButton *bApplyTh;

	int histoR[257];
	int histoG[257];
	int histoB[257];

private slots:
	void gammaChangeValue(int);
	void colorCorrectionChangeValue(int);

	void sliderRChangeValue(int);
	void sliderGChangeValue(int);
	void sliderBChangeValue(int);
	void sliderAllChangeValue(QRgb);

	void spinInChangeValue(int);
	void spinOutChangeValue(int);

	void bNormHistoClicked(void);
	void bShuffleGrayClicked(void);
	void bShuffleColorClicked(void);
	void bApplyThClicked(void);
	void bResetClicked(void);

	void thresholdRMinChanged(uchar);
	void thresholdGMinChanged(uchar);
	void thresholdBMinChanged(uchar);
	void thresholdRMaxChanged(uchar);
	void thresholdGMaxChanged(uchar);
	void thresholdBMaxChanged(uchar);


private:
	void updateHistogramView();
	void dialRestore();
	void saveGammaCurrentImgptr();
	void saveColorCurrentImgptr();

};

#endif
