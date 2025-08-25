# Makefile for BLINK DB

# Compiler and flags
CXX = g++
CXXFLAGS = -std=c++14 -Wall -Wextra -pedantic -I./include

# Directories
SRC_DIR = src
INCLUDE_DIR = include
OBJ_DIR = obj
BIN_DIR = bin
DOC_DIR = doc

# Source files
SRCS = $(wildcard $(SRC_DIR)/*.cpp)
OBJS = $(patsubst $(SRC_DIR)/%.cpp, $(OBJ_DIR)/%.o, $(SRCS))

# Targets
SERVER = $(BIN_DIR)/server
CLIENT = $(BIN_DIR)/client

# Platform-specific settings
UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Linux)
    CXXFLAGS += -D__linux__
    LDFLAGS = -pthread
else
    LDFLAGS = -pthread
endif

# Default target
all: $(SERVER) $(CLIENT)

# Create directories
$(OBJ_DIR) $(BIN_DIR):
	mkdir -p $@

# Compile source files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Link server (exclude client.o)
$(SERVER): $(filter-out $(OBJ_DIR)/client.o, $(OBJS)) | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

# Link client
$(CLIENT): $(OBJ_DIR)/client.o $(OBJ_DIR)/resp.o | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

# Clean
clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR) $(DOC_DIR)

# Generate documentation
docs:
	doxygen Doxyfile

# Run benchmark tests
benchmark: $(SERVER)
	@echo "Running benchmark with 10,000 requests and 10 connections"
	redis-benchmark -p 9001 -n 10000 -c 10 -t set,get
	@echo "Running benchmark with 100,000 requests and 100 connections"
	redis-benchmark -p 9001 -n 100000 -c 100 -t set,get
	@echo "Running benchmark with 1,000,000 requests and 1000 connections"
	redis-benchmark -p 9001 -n 1000000 -c 1000 -t set,get

# Run
run: $(SERVER)
	./$(SERVER)

# Run client
run-client: $(CLIENT)
	./$(CLIENT)

.PHONY: all clean docs benchmark run run-client
