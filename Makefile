# Makefile для сервера курсовой работы (вариант 35)

# Компилятор и флаги
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
LDFLAGS = -lcryptopp

# Имя исполняемого файла
TARGET = server

# Исходные файлы
SRCS = main.cpp \
       ServerApp.cpp \
       CLI.cpp \
       Logger.cpp \
       NetworkServer.cpp \
       ClientSession.cpp \
       Authenticator.cpp \
       AuthDB.cpp \
       Calculator.cpp

# Объектные файлы (автоматически из SRCS)
OBJS = $(SRCS:.cpp=.o)

# Цель по умолчанию
all: $(TARGET)
	@echo "✅ Сборка завершена: $(TARGET)"

# Сборка исполняемого файла из объектных
$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

# Компиляция каждого .cpp в .o
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Очистка объектных файлов и исполняемого файла
clean:
	rm -f $(OBJS) $(TARGET)
	@echo "🧹 Очистка завершена"

# Пересборка (очистка + сборка)
rebuild: clean all

# Запуск сервера с параметрами по умолчанию
run: $(TARGET)
	./$(TARGET) -p 33333 -d ~/vcalc.conf -l ~/vcalc.log


