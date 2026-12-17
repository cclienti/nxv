#include <algorithm>
#undef Min_
#undef Max_

#include <iostream>
#include <QApplication>
#include <QCoreApplication>
#include <QScrollArea>
#include <QDesktopWidget>
#include <QTextEdit>
#include <QFile>
#include <QImage>
#include <QTextStream>
#include <QStringList>
#include <QString>
#include <QDir>
#include "ImDisplayWidget.h"
#include "HistoWidget.h"
#include "ProfileLineWidget.h"
#include "ViewImageSurface3D.h"
#include "FileListWidget.h"
#include "version.h"


/*Option must be specified like this : nxv +p10 -lNoResize ... */
void parseOptionAndImage(int argc, char *argv[], 
			 QStringList *cmdoption,
			 QStringList *imagelist) {
  QFile f;
  QString str;
  char *plast;

  for(int i=1 ; i<argc ; i++) {
    if((*argv[i]=='-')||(*argv[i]=='+')) {
      cmdoption->append(QString(argv[i]));
    }else {
      str="";
      if((*argv[i])=='"') {
	do {
	  str+=QString(argv[i]);
	  plast = argv[i]+strlen(argv[i])-1;
	  i++;
	}while((*plast)!='"');	
      }else {
	str = QString(argv[i]);
      }
      f.setFileName(str);
      if(f.exists()) imagelist->append(str);
    }
  }


}

/* Erase File in the list */
void eraseCmdLineOpenFile(QStringList *flist) {
  for (int i = 0; i < flist->size(); ++i) {
    QFile f(flist->at(i));
    f.remove();
  }
}


int getIntegerOption(int sizePatternToRemove,QString opt) {
  opt.remove(0,sizePatternToRemove);
  return opt.toInt();
}

float getFloatOption(int sizePatternToRemove,QString opt) {
  opt.remove(0,sizePatternToRemove);
  return opt.toFloat();
}

void parseWidthHeight(QStringList *option,int *width,int *height) {
  QStringList opt;

  opt=option->filter("-w");
  if(opt.size()>0) {
    *width=getIntegerOption(2,opt.at(0));
  }

  opt=option->filter("-h");
  if(opt.size()>0) {
    *height=getIntegerOption(2,opt.at(0));
  }

}

float parseZoom(QStringList *option) {
  QStringList opt;
  opt=option->filter("-z");
  if(opt.size()>0) {
    float x = getFloatOption(2,opt.at(0));
    return x < 0.12 ? 0.12 : x;
  }
  return 1;
}

void parseVersion(QStringList *option) {
  int major = NXV_MAJOR_VERSION;
  int minor = NXV_MINOR_VERSION;
  
  for(int i=0 ; i<option->count(); i++) {
    QString str = option->at(i);
    if(str.contains("-v")) 
       std::cout<<"NxV Version : "<<major<<"."<<minor<<std::endl;
  }
}


int main( int argc, char **argv ) {
  QApplication a( argc, argv );
  QScrollArea *sa;
  HistoWidget *hw;
  QTextEdit *te;
  ProfileLineWidget *pl;
  ImDisplayWidget *pw;
  ViewImageSurface3D *vs3d;
  FileListWidget *flw;
  QDesktopWidget *desktop = QApplication::desktop();

  QPalette pal;  
  int iwidth, iheight;
  QStringList option, filelist;
  QFile helpFile(":/help/readme.txt");
  int ret_exec;
  double zoomf;

 
  parseOptionAndImage(argc,argv,&option,&filelist);
  zoomf=parseZoom(&option);
  parseVersion(&option);

  //we must respect the instance order
  sa = new QScrollArea(  );
  pw = new ImDisplayWidget( &filelist, sa );
  hw = new HistoWidget(  );
  te = new QTextEdit( );
  pl = new ProfileLineWidget();
  vs3d = new ViewImageSurface3D();
  flw = new FileListWidget();

  vs3d->hide();
  vs3d->resize(512,512);
    
  flw->resize(400,400);
  //flw->hide();
  //flw->show();

  pw->imageSize(&iwidth,&iheight);
  pw->setAttribute(Qt::WA_QuitOnClose,true);

  parseWidthHeight(&option,&iwidth,&iheight);
  pw->setZoomFactor(zoomf);

  pal.setColor( QPalette::Background, QColor( Qt::black ) );
  sa->setPalette(pal);
  sa->setWidgetResizable( true );
  sa->setWidget( pw );
  sa->setMaximumSize( desktop->width(), desktop->height());
  sa->resize( ((int) (iwidth*zoomf))+4, ((int) (iheight*zoomf))+4);
  sa->show();
  hw->setFixedWidth(630);
  hw->hide();

  pl->resize(512,320);
  
  if (helpFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
    QString version;
    version.sprintf("Version %01d.%d\n",NXV_MAJOR_VERSION,NXV_MINOR_VERSION);
    te->append(version);
 
    QTextStream helpin(&helpFile);
    while (!helpin.atEnd()) {
      QString line = helpin.readLine();
      te->append(line);    
    }
    te->setReadOnly(true);
    te->setFixedSize(800,600);
    te->setAcceptRichText(true);
    te->moveCursor(QTextCursor::Start,QTextCursor::MoveAnchor);
    te->hide();
  }

  pw->setFocus(Qt::OtherFocusReason);
  //->grabKeyboard();
  //pw->hide();
  //pw->show();

  a.connect( &a, SIGNAL(lastWindowClosed()), &a, SLOT(quit()) );
  a.connect( pw, SIGNAL(closeWindow(void)), &a, SLOT(quit()) );

  a.connect( hw, SIGNAL(imageChanged()), pw, SLOT(imageChanged()));
  a.connect( hw, SIGNAL(windowClosed()), pw, SLOT(histoWindowClose()));
  a.connect( pw, SIGNAL(sendPtrImage(QImage*)), hw, SLOT(getPtrImage(QImage*)));
  a.connect( pw, SIGNAL(hideHisto()), hw, SLOT(hide()));
  a.connect( pw, SIGNAL(showHisto()), hw, SLOT(show()));
  a.connect( pw, SIGNAL(sendPtrImageKpPrevSet(QImage*)), hw,SLOT(getPtrImageKpPrevClrTbl(QImage*)));
  a.connect( pw, SIGNAL(colorSelected(int)), hw, SLOT(selectColorInColorTable(int)));

  a.connect( pw, SIGNAL(sendPtrImageKpPrevSet(QImage*)),  pl, SLOT(getPtrImage(QImage*)));
  a.connect( pw, SIGNAL(sendPtrImage(QImage*)), pl, SLOT(getPtrImage(QImage*)));
  a.connect( pw, SIGNAL(newProfileCoord(QPoint,QPoint)), pl, SLOT(updateLineCoordinate(QPoint,QPoint)));
  a.connect( hw, SIGNAL(imageChanged()), pl, SLOT(imageChanged()));
  a.connect( pw, SIGNAL(showProfile()),pl,SLOT(show()));
  a.connect( pw, SIGNAL(hideProfile()),pl,SLOT(hide()));

  a.connect( pw, SIGNAL(showHelp()), te, SLOT(show()));
  a.connect( pw, SIGNAL(hideHelp()), te, SLOT(hide()));
  
  a.connect( pw, SIGNAL(sendPtrImageToView3D(QImage*)), vs3d, SLOT(getPtrImage(QImage*)));
  a.connect( pw, SIGNAL(show3D()), vs3d, SLOT(show()));
  a.connect( pw, SIGNAL(hide3D()), vs3d, SLOT(hide()));
  a.connect( vs3d, SIGNAL(windowClosed()), pw, SLOT(view3dWindowClose()));
  a.connect( pw, SIGNAL(save3Dview(QString)), vs3d, SLOT(saveView(QString)));
  a.connect( pw, SIGNAL(zoomFactorInit()), vs3d, SLOT(restoreView()));

  a.connect( pl, SIGNAL(windowClosed()), pw, SLOT(profileWindowClose()));

  a.connect( flw, SIGNAL(windowClosed()), pw, SLOT(fileListWindowClose()));
  a.connect( pw, SIGNAL(showFileList()), flw, SLOT(show()));
  a.connect( pw, SIGNAL(hideFileList()), flw, SLOT(hide()));
  a.connect( pw, SIGNAL(updateFileList(QStringList)), flw, SLOT( updateList(QStringList)));
  a.connect( flw, SIGNAL(fileSelected(int)) , pw, SLOT(loadImageInList(int)));

  ret_exec = a.exec();

  
  if(option.contains("-RM")) {
    eraseCmdLineOpenFile(&filelist);
  }

  return ret_exec;

}
