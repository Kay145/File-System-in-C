# Compiler settings
CC = gcc
CFLAGS = -Wall -Wextra -g -Iinclude

# Directories
SRC_DIR = src
OBJ_DIR = obj
INC_DIR = include

# Target executable name
TARGET = my_fs

# Find all .c files in the src directory
SRCS = $(wildcard $(SRC_DIR)/*.c)

# Convert the list of .c files into a list of .o object files inside the obj directory
OBJS = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRCS))

# Default rule: build the target executable
all: $(TARGET)

# Rule to link the object files into the final executable
$(TARGET): $(OBJS)
	@echo "Linking executable: $@"
	$(CC) $(CFLAGS) $^ -o $@

# Rule to compile source files into object files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	@echo "Compiling: $<"
	$(CC) $(CFLAGS) -c $< -o $@

# Rule to safely create the object directory if it doesn't exist
$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

# Clean rule to wipe compiled binaries and start fresh
clean:
	@echo "Cleaning up build artifacts..."
	rm -rf $(OBJ_DIR) $(TARGET) virtual_disk.bin

# Phony targets declaration (prevents conflicts with files named 'all' or 'clean')
.PHONY: all clean