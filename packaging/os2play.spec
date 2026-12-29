Name:           os2play
Version:        0.4
Release:        1%{?dist}
Summary:        Game library for ArcaOS on top of rpm and yum
License:        BSD-3-Clause
Group:          Amusements/Games
URL:            https://github.com/OS2World/OS2Play
AutoReqProv:    no
Requires:       qt6-qtbase
Requires:       qt6-qtbase-gui
Requires:       yum
Requires:       os2play-catalogue

%description
Browse, install and start freeware and open source games. Uses yum underneath.

%install
rm -rf %{buildroot}
mkdir -p %{buildroot}%{_bindir}
cp D:/Projects/Qt/OS2Play/bin/os2play.exe %{buildroot}%{_bindir}/

%files
%{_bindir}/os2play.exe
