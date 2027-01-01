# no lxLite pass: it hangs on the program with the icon resource
%global __os_install_post %{nil}
%global debug_package %{nil}

Name:           os2play
Version:        0.7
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
mkdir -p %{buildroot}%{_bindir} %{buildroot}%{_datadir}/os2play
cp D:/Projects/Qt/OS2Play/bin/os2play.exe %{buildroot}%{_bindir}/
cp D:/Projects/Qt/OS2Play/assets/os2play.ico D:/Projects/Qt/OS2Play/assets/os2play.png %{buildroot}%{_datadir}/os2play/

# the program object on the Desktop
%post
%wps_object_create_begin
OS2PLAY_APP:WPProgram|OS2Play|<WP_DESKTOP>|EXENAME=((%{_bindir}/os2play.exe));PROGTYPE=PM;ICONFILE=((%{_datadir}/os2play/os2play.ico))
%wps_object_create_end

# only on a real uninstall: during an upgrade the old package runs this after the new %post
%postun
if [ "$1" = 0 ]; then
%wps_object_delete_all
fi

%files
%{_bindir}/os2play.exe
%{_datadir}/os2play/os2play.ico
%{_datadir}/os2play/os2play.png
