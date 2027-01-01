# Plain Makefile: qmake cannot parse this GCC (9.2) include paths, and the program
# declares no Qt meta-objects, so no moc is needed.  Flags follow mkspecs/os2-g++.
SHELL = /@unixroot/usr/bin/sh
export SHELL
QT = /@unixroot/usr/lib/qt6
CXXFLAGS = -std=c++17 -O2 -Zomf -march=i686 -mstackrealign -Wall -DQT_NO_IPV6 -DQT_NO_DEBUG \
           -I$(QT)/include -I$(QT)/include/QtCore -I$(QT)/include/QtGui -I$(QT)/include/QtWidgets
LDFLAGS = -Zomf -Zstack 0x2000 -Zhigh-mem -Zlinker "DISABLE 1121" -Zlinker /PM:PM -Zno-fork
LIBS = -L$(QT)/lib -lQt6Widgets_dll -lQt6Gui_dll -lQt6Core_dll -lpthread -lcx

bin/os2play.exe: obj/main.o obj/lang.o obj/os2play.res
	@mkdir -p bin
	g++ $(LDFLAGS) -o $@ obj/main.o obj/lang.o $(LIBS)
	wrc -q -bt=os2 obj/os2play.res $@

obj/os2play.res: src/os2play.rc assets/os2play.ico
	@mkdir -p obj
	cd src && wrc -q -r -bt=os2 -fo=../obj/os2play.res os2play.rc

obj/main.o: src/main.cpp
	@mkdir -p obj
	g++ $(CXXFLAGS) -c -o $@ $<

obj/lang.cpp: src/lang/lang.qrc $(wildcard src/lang/*.json)
	@mkdir -p obj
	$(QT)/bin/rcc.exe -name lang src/lang/lang.qrc -o $@

obj/lang.o: obj/lang.cpp
	g++ $(CXXFLAGS) -c -o $@ $<

clean:
	rm -rf obj bin
