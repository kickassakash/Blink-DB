# Compiler and flags
CXX = g++
CXXFLAGS = -std=c++17 -Wall -O2

# Directories
SRC_DIR = src
INCLUDE_DIR = include

# Target executable
TARGET = blink_db

# Source and object files
SRCS = $(SRC_DIR)/storage_engine.cpp $(SRC_DIR)/repl.cpp
OBJS = $(SRCS:.cpp=.o)

# Default rule to build the executable
all: $(TARGET)

# Rule to link object files into the final executable
$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

# Rule to compile source files into object files
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -I$(INCLUDE_DIR) -c -o $@ $<

# Clean up generated files
.PHONY: clean
clean:
	rm -f $(OBJS) $(TARGET)
