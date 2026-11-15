CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall
SRC = src/common.cpp src/spec.cpp src/abstraction.cpp src/synthesis.cpp src/simulation.cpp

robot: $(SRC) src/main.cpp
	$(CXX) $(CXXFLAGS) $(SRC) src/main.cpp -o robot

tests: $(SRC) src/tests.cpp
	$(CXX) $(CXXFLAGS) $(SRC) src/tests.cpp -o tests

clean:
	rm -rf robot tests output
