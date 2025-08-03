# Nome do executável
TARGET = app

# Compiladores e flags
CXX = g++
CC = gcc

CXXFLAGS = -std=c++17 -Wall -Wextra -pthread -DNO_SSL
CFLAGS = -Wall -Wextra -pthread -DNO_SSL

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
