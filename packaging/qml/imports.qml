// Not used by NxV at run time. The 3D view (Qt Graphs in a QQuickWidget) is
// built in C++, but it needs these QML modules: the deployment tools
// (windeployqt --qmldir, linuxdeploy-plugin-qt QML_SOURCES_PATHS) scan this
// file to know which ones to bundle.
import QtQuick
import QtQuick3D
import QtGraphs

Item {}
