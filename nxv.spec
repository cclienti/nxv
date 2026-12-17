Summary: An image viewer for 2D image processing algorithm checking
Name: nxv
Version: 0.60
Release: 1
License: GPL
Group: Applications/Multimedia
URL: http://nxv.sourceforge.net
Source0: %{name}-%{version}.tar.gz
BuildRoot: %{_tmppath}/%{name}-%{version}-root

%description
NxV is an 2D image editor with functionalities dedicated to people
who use images analysis systems. Functionalities are :
- 2D image Display
- Histogram view
- Profile of a line
- 3D projections
- mirror images, transpose, invert images, ...
Many files are supported

%prep
%setup -q

%build
qmake-qt4 nxv.pro
make

%install
rm -rf $RPM_BUILD_ROOT
mkdir -p $RPM_BUILD_ROOT/usr/bin
install -s -m 755 nxv $RPM_BUILD_ROOT/usr/bin/nxv
strip -R .comment $RPM_BUILD_ROOT/usr/bin/nxv

%clean
rm -rf $RPM_BUILD_ROOT


%files
%defattr(-,root,root)
%doc README TODO COPYING

/usr/bin/nxv

%changelog
* Wed Nov 14 2007  <impchris@users.sourceforge.net> - 
- Initial build.

