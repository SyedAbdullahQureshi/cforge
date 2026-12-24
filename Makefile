# CForge Compiler Makefile

# Compiler and flags
# Use the platform compiler unless the caller selects another.
CC ?= cc
CFLAGS := -Wall -Wextra -Wpedantic -std=c99 -g -MMD -MP
LDFLAGS :=

# Directories
SRC_DIR := src
INCLUDE_DIR := include
BUILD_DIR := build
TEST_DIR := tests
EXAMPLE_DIR := examples

# Output
TARGET := $(BUILD_DIR)/cforge
TEST_TARGET := $(BUILD_DIR)/test_runner

# Source files
MAIN_SRCS := $(SRC_DIR)/main.c $(SRC_DIR)/source_file.c $(SRC_DIR)/token.c $(SRC_DIR)/lexer.c $(SRC_DIR)/ast.c $(SRC_DIR)/parser.c
MAIN_OBJS := $(MAIN_SRCS:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)

TEST_SRCS := $(TEST_DIR)/test_runner.c $(SRC_DIR)/source_file.c $(SRC_DIR)/token.c $(SRC_DIR)/lexer.c $(SRC_DIR)/ast.c $(SRC_DIR)/parser.c
TEST_OBJS := $(TEST_SRCS:$(TEST_DIR)/%.c=$(BUILD_DIR)/%.o)
TEST_OBJS := $(TEST_OBJS:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)

.DEFAULT_GOAL := all
-include $(wildcard $(BUILD_DIR)/*.d)

# Default target
all: $(TARGET)

# Create build directory
$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

# Compile object files
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INCLUDE_DIR) -c $< -o $@

$(BUILD_DIR)/test_runner.o: $(TEST_DIR)/test_runner.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INCLUDE_DIR) -c $< -o $@

# Link main executable
$(TARGET): $(MAIN_OBJS)
	$(CC) $(CFLAGS) $(MAIN_OBJS) $(LDFLAGS) -o $@

# Link test executable
$(TEST_TARGET): $(TEST_OBJS)
	$(CC) $(CFLAGS) $(TEST_OBJS) $(LDFLAGS) -o $@

# Build tests
tests: $(TEST_TARGET)

# Run tests
run-tests: tests
	@echo "Running CForge test suite..."
	@$(TEST_TARGET)

# Clean build artifacts
clean:
	@rm -rf $(BUILD_DIR)
	@echo "Cleaned build artifacts"

# Build and run tests
test: clean all run-tests

# Phony targets
.PHONY: all tests run-tests clean test

# Help
help:
	@echo "CForge Makefile targets:"
	@echo "  make              - Build the CForge compiler"
	@echo "  make tests        - Build the test suite"
	@echo "  make run-tests    - Build and run tests"
	@echo "  make test         - Clean, build, and run tests"
	@echo "  make clean        - Remove all build artifacts"
	@echo "  make help         - Show this message"
