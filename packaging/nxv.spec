Name:           nxv
Version:        0.62
Release:        1%{?dist}
Summary:        Image viewer for checking image processing results
License:        GPL-2.0-or-later
URL:            http://nxv.sourceforge.net
# git archive --prefix=nxv-%{version}/ -o nxv-%{version}.tar.gz v%{version}
Source0:        %{name}-%{version}.tar.gz

BuildRequires:  cmake >= 3.21
BuildRequires:  gcc-c++
BuildRequires:  ninja-build
BuildRequires:  qt6-qtbase-devel
BuildRequires:  qwt-qt6-devel
BuildRequires:  qwtplot3d-qt6-devel

%description
NxV is a 2D image viewer for people who develop image processing
algorithms. It provides:
- histograms, normalisation, gamma and false colours
- line profiles and 3D projection of the image levels
- crop, mirror, transpose and invert
- automatic reload of images when their file changes

%prep
%autosetup

%build
%cmake -G Ninja -DNXV_SURFACE_VIEW=ON
%cmake_build

%install
%cmake_install

%check
%ctest

%files
%license COPYING
%doc README.md TODO
%{_bindir}/nxv
%{_datadir}/applications/nxv.desktop
%{_datadir}/icons/hicolor/32x32/apps/nxv.png

%changelog
* Wed Nov 14 2007 impchris <impchris@users.sourceforge.net> - 0.60-1
- Initial build.
