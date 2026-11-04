CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra
LDFLAGS = -lcryptopp

SRCS = main.cpp ServerApp.cpp CLI.cpp Logger.cpp \
       NetworkServer.cpp ClientSession.cpp \
       Authenticator.cpp AuthDB.cpp Calculator.cpp

OBJS = $(SRCS:.cpp=.o)
TARGET = server

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

run: $(TARGET)
	./$(TARGET) -p 33333 -d ~/vcalc.conf -l ~/vcalc.log

.PHONY: all clean run
