CXX = g++
CXXFLAGS = -Wall -Wextra -std=c++17
CPPFLAGS = -Iinclude

all:
	mkdir -p bin
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) src/Engine/*.cpp src/Engine/AppManager/*.cpp src/Engine/ColorManager/*.cpp src/Engine/WorkspaceManager/*.cpp src/Apps/*/*.cpp src/Apps/Bar/BarComponents/*.cpp src/Engine/Components/*.cpp src/Engine/Utils/*.cpp src/main.cpp -lncursesw -o bin/main
