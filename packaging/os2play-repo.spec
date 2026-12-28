Name:           os2play-repo
Version:        1
Release:        1%{?dist}
Summary:        yum repository of OS2Play
License:        BSD-3-Clause
BuildArch:      noarch
AutoReqProv:    no

%description
Tells yum where the OS2Play packages are.

%install
rm -rf %{buildroot}
mkdir -p %{buildroot}/@unixroot/etc/yum/repos.d
cat > %{buildroot}/@unixroot/etc/yum/repos.d/os2play.repo <<'REPO'
[os2play]
name=OS2Play games
baseurl=https://os2world.github.io/OS2Play/repo/
enabled=1
gpgcheck=0
REPO

%files
%config(noreplace) /@unixroot/etc/yum/repos.d/os2play.repo
