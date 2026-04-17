CXX = g++
CXXFLAGS = -std=c++17 -O2 -pthread -I../common
TARGET = client_terminal
SRC = main.cpp

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -f $(TARGET)
