CXX = g++
CXXFLAGS = -std=c++11 -Wall -pthread

all: server

server: backend/main.cpp
	$(CXX) $(CXXFLAGS) -Ibackend backend/main.cpp -o server

clean:
	rm -f server

run: server
	./server
