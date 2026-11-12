
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
LDFLAGS = -lcryptopp


TARGET = server


SRCS = main.cpp \
       ServerApp.cpp \
       CLI.cpp \
       Logger.cpp \
       NetworkServer.cpp \
       ClientSession.cpp \
       Authenticator.cpp \
       AuthDB.cpp \
       Calculator.cpp


OBJS = $(SRCS:.cpp=.o)


all: $(TARGET)
	@echo "Сборка завершена: $(TARGET)"

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

# Компиляция каждого .cpp в .o
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@


clean:
	rm -f $(OBJS) $(TARGET)
	@echo " Очистка завершена"


rebuild: clean all

# Запуск сервера 
run: $(TARGET)
	./$(TARGET) -p 33333 -d ~/vcalc.conf -l ~/vcalc.log


