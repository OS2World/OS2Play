# Plain Makefile: qmake cannot parse this GCC (9.2) include paths, and the program
# declares no Qt meta-objects, so no moc is needed.  Flags follow mkspecs/os2-g++.
SHELL = /@unixroot/usr/bin/sh
export SHELL
QT = /@unixroot/usr/lib/qt6
CXXFLAGS = -std=c++17 -O2 -Zomf -march=i686 -mstackrealign -Wall -DQT_NO_IPV6 -DQT_NO_DEBUG \
           -I$(QT)/include -I$(QT)/include/QtCore -I$(QT)/include/QtGui -I$(QT)/include/QtWidgets
LDFLAGS = -Zomf -Zstack 0x2000 -Zhigh-mem -Zlinker "DISABLE 1121" -Zlinker /PM:PM -Zno-fork
LIBS = -L$(QT)/lib -lQt6Widgets_dll -lQt6Gui_dll -lQt6Core_dll -lpthread -lcx

bin/os2play.exe: obj/main.o
	@mkdir -p bin
	g++ $(LDFLAGS) -o $@ $^ $(LIBS)

obj/main.o: src/main.cpp
	@mkdir -p obj
	g++ $(CXXFLAGS) -c -o $@ $<

clean:
	rm -rf obj bin
