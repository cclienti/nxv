cmake_minimum_required(VERSION 3.21)

project(nxv
    DESCRIPTION "Image viewer for checking image processing results"
    HOMEPAGE_URL "http://nxv.sourceforge.net"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

option(NXV_BUILD_TESTS "Build the unit tests" ON)
set(NXV_VERSION "" CACHE STRING "Version to use instead of the one read from git")
set(NXV_SURFACE_VIEW AUTO CACHE STRING "Build the 3D view, which needs Qt Graphs (ON, OFF or AUTO)")
set_property(CACHE NXV_SURFACE_VIEW PROPERTY STRINGS AUTO ON OFF)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup()

# --- Qwt, for the line profile (no CMake package: search it) ----------------

find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(PC_QWT QUIET Qt6Qwt6)
endif()
find_path(QWT_INCLUDE_DIR qwt_plot.h
    HINTS ${PC_QWT_INCLUDE_DIRS}
    PATH_SUFFIXES qt6/qwt qwt-qt6 qwt6 qwt)
find_library(QWT_LIBRARY NAMES qwt-qt6 qwt HINTS ${PC_QWT_LIBRARY_DIRS})
if(NOT QWT_INCLUDE_DIR OR NOT QWT_LIBRARY)
    message(FATAL_ERROR "Qwt 6.2+ for Qt 6 not found (Fedora: qwt-qt6-devel). "
                        "Set QWT_INCLUDE_DIR and QWT_LIBRARY.")
endif()
add_library(Qwt::Qwt UNKNOWN IMPORTED)
set_target_properties(Qwt::Qwt PROPERTIES
    IMPORTED_LOCATION "${QWT_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${QWT_INCLUDE_DIR}"
    INTERFACE_LINK_LIBRARIES Qt6::Widgets)
if(WIN32)
    # Qwt is built as a DLL: its headers must import the symbols.
    set_property(TARGET Qwt::Qwt APPEND PROPERTY INTERFACE_COMPILE_DEFINITIONS QWT_DLL)
endif()

if(NOT NXV_SURFACE_VIEW STREQUAL "OFF")
    find_package(Qt6 6.12 QUIET COMPONENTS Graphs GraphsWidgets QuickWidgets)
    if(Qt6GraphsWidgets_FOUND AND Qt6QuickWidgets_FOUND)
        set(NXV_HAVE_SURFACE_VIEW ON)
    elseif(NXV_SURFACE_VIEW STREQUAL "ON")
        message(FATAL_ERROR "Qt Graphs 6.12+ not found (Fedora: qt6-qtgraphs-devel). "
                            "Set NXV_SURFACE_VIEW=OFF to build without the 3D view.")
    endif()
endif()
message(STATUS "NxV 3D view: ${NXV_HAVE_SURFACE_VIEW}")

# --- Common compile settings -------------------------------------------------

add_library(nxv_settings INTERFACE)
target_compile_definitions(nxv_settings INTERFACE
    QT_NO_CAST_FROM_BYTEARRAY
    QT_NO_URL_CAST_FROM_STRING
    QT_USE_QSTRINGBUILDER
    QT_DISABLE_DEPRECATED_UP_TO=0x060500)
if(MSVC)
    target_compile_options(nxv_settings INTERFACE /W4 /permissive-)
else()
    target_compile_options(nxv_settings INTERFACE -Wall -Wextra -Wpedantic)
endif()

# --- Version, read from git at each build (see cmake/GitVersion.cmake) -------

find_package(Git QUIET)
set(NXV_VERSION_HEADER ${CMAKE_CURRENT_BINARY_DIR}/generated/nxv_version.h)
add_custom_target(nxv_version
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_DIR=${PROJECT_SOURCE_DIR}
        -DOUTPUT=${NXV_VERSION_HEADER}
        -DGIT_EXECUTABLE=${GIT_EXECUTABLE}
        -DOVERRIDE=${NXV_VERSION}
        -P ${PROJECT_SOURCE_DIR}/cmake/GitVersion.cmake
    BYPRODUCTS ${NXV_VERSION_HEADER}
    VERBATIM)
add_library(nxv_version_header INTERFACE)
add_dependencies(nxv_version_header nxv_version)
target_include_directories(nxv_version_header INTERFACE ${CMAKE_CURRENT_BINARY_DIR}/generated)

# --- Image operations library (no GUI, unit tested) -------------------------

add_library(nxv_core STATIC
    src/ImageDocument.cpp src/ImageDocument.h
    src/ImageOps.cpp src/ImageOps.h)
target_include_directories(nxv_core PUBLIC src)
target_link_libraries(nxv_core PUBLIC Qt6::Gui PRIVATE nxv_settings)

# --- Application -------------------------------------------------------------

# Everything but main(), so that the GUI tests can use it.
add_library(nxv_gui STATIC
    src/ColorTableWidget.cpp src/ColorTableWidget.h
    src/FileListWindow.cpp src/FileListWindow.h
    src/ChannelNames.cpp src/ChannelNames.h
    src/HistogramPlot.cpp src/HistogramPlot.h
    src/HistogramWindow.cpp src/HistogramWindow.h
    src/ImageView.cpp src/ImageView.h
    src/ProfileWindow.cpp src/ProfileWindow.h
    src/ViewerWindow.cpp src/ViewerWindow.h)
qt_add_resources(nxv_gui nxv_images PREFIX /images BASE resources FILES resources/start.png)
qt_add_resources(nxv_gui nxv_icons PREFIX /icons BASE resources FILES resources/icon.png)
qt_add_resources(nxv_gui nxv_help PREFIX /help BASE resources FILES resources/help.md)
target_link_libraries(nxv_gui PUBLIC nxv_core Qt6::Widgets Qwt::Qwt
    PRIVATE nxv_settings nxv_version_header)

if(NXV_HAVE_SURFACE_VIEW)
    target_sources(nxv_gui PRIVATE src/SurfaceWindow.cpp src/SurfaceWindow.h)
    target_compile_definitions(nxv_gui PUBLIC NXV_HAVE_SURFACE_VIEW)
    target_link_libraries(nxv_gui PUBLIC Qt6::GraphsWidgets Qt6::QuickWidgets)
endif()

qt_add_executable(nxv WIN32 MACOSX_BUNDLE src/main.cpp)
target_link_libraries(nxv PRIVATE nxv_gui nxv_settings nxv_version_header)
if(WIN32)
    target_sources(nxv PRIVATE packaging/windows/nxv.rc)
endif()

install(TARGETS nxv BUNDLE DESTINATION . RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
if(UNIX AND NOT APPLE)
    install(FILES packaging/nxv.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES packaging/nxv.png DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/32x32/apps)
endif()

# --- Tests -------------------------------------------------------------------

if(NXV_BUILD_TESTS)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    enable_testing()
    function(nxv_add_test name)
        qt_add_executable(${name} tests/${name}.cpp)
        target_link_libraries(${name} PRIVATE ${ARGN} nxv_settings Qt6::Test)
        add_test(NAME ${name} COMMAND ${name})
        set_tests_properties(${name} PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)
    endfunction()
    nxv_add_test(tst_imageops nxv_core)
    nxv_add_test(tst_viewer nxv_gui)
endif()
