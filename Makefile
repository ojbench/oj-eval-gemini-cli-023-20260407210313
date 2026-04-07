CXX = g++
CXXFLAGS = -O3 -std=c++17

all: code

code: code.cpp deque.hpp
	$(CXX) $(CXXFLAGS) code.cpp -o code

clean:
	rm -f code
