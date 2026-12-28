@echo off
rem Build OS2Play on ArcaOS (needs gcc-c++, make and the qt6-qtbase-devel RPM). Log: build.log
set UNIXROOT=C:
set EMXOMFLD_TYPE=WLINK
set EMXOMFLD_LINKER=wl.exe
set EMXOMFLD_PRELINK=0
set PATH=C:\usr\bin;%PATH%
D:
cd \Projects\Qt\OS2Play
make > build.log 2>&1
if errorlevel 1 echo FAILED - see build.log
if exist bin\os2play.exe copy catalogue\catalogue.json bin >> build.log 2>&1
type build.log
