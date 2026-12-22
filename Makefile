# Compiler and flags
CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Iinclude -fPIC

# Directories and files
SRC_DIR  := src
OBJ_DIR  := build
LIB_DIR  := lib

SRCS     := $(wildcard $(SRC_DIR)/*.cpp)
OBJS     := $(patsubst $(SRC_DIR)/%.cpp,$(OBJ_DIR)/%.o,$(SRCS))

# Library names (Linux/macOS style; must start with 'lib' for -l linking)
STATIC_LIB := $(LIB_DIR)/libmathutils.a
SHARED_LIB := $(LIB_DIR)/libmathutils.so
APP        := app

# Default target
all: $(STATIC_LIB) $(APP)

# 1. Compile source files into object files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# 2. Create static library (.a) using 'ar'
$(STATIC_LIB): $(OBJS) | $(LIB_DIR)
	ar rcs $@ $^

# 3. Create shared library (.so) [optional target: run `make shared`]
shared: $(SHARED_LIB)
$(SHARED_LIB): $(OBJS) | $(LIB_DIR)
	$(CXX) -shared -o $@ $^

# 4. Link main.cpp with the static library
$(APP): tests/test.cpp $(STATIC_LIB)
	$(CXX) $(CXXFLAGS) tests/test.cpp -L$(LIB_DIR) -lmathutils -o $@

# Create output directories if missing
$(OBJ_DIR) $(LIB_DIR):
	mkdir -p $@

# Clean up generated files
clean:
	rm -rf $(OBJ_DIR) $(LIB_DIR) $(APP)

.PHONY: all shared clean

