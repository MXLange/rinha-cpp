# Nome do executável
TARGET = app

# Compiladores e flags
CXX = g++
CC = gcc

# Otimizações adicionadas: -O3 -march=native -flto -fno-omit-frame-pointer -DNDEBUG
CXXFLAGS = -std=c++17 -Wall -Wextra -pthread -DNO_SSL -O3 -march=native -flto -fno-omit-frame-pointer -DNDEBUG
CFLAGS = -Wall -Wextra -pthread -DNO_SSL -O3 -march=native -flto -fno-omit-frame-pointer -DNDEBUG

# Diretórios de include
INCLUDES = -I. -I./json/include -I./civetweb/include

CPP_SRCS = main.cpp handler.cpp memory.cpp fetch.cpp civetweb/src/CivetServer.cpp civetweb/src/civetweb.cpp
C_SRCS = civetweb/src/civetweb.c

# Objetos
CPP_OBJS = $(CPP_SRCS:.cpp=.o)
C_OBJS = $(C_SRCS:.c=.o)
OBJS = $(CPP_OBJS) $(C_OBJS)

# Regra padrão
all: $(TARGET)

# Linkagem (note o -lcurl adicionado)
$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $^ -o $@ -lcurl

# Compila arquivos C++
%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Compila arquivos C
%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# Limpar
clean:
	rm -f $(TARGET) $(OBJS)
