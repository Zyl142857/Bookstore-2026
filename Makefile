CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra

code: main.cpp $(wildcard *.hpp)
	$(CXX) $(CXXFLAGS) main.cpp -o code

clean:
	rm -f code