# Makefile for ZUC-256 Stream Cipher Implementation
# ZUC-256 流密码实现的 Makefile
#
# Usage / 用法:
#   make          - Build library and tests / 编译库和测试
#   make test     - Run all tests / 运行所有测试
#   make clean    - Remove build artifacts / 删除构建产物
#   make lib      - Build static library only / 仅编译静态库
#
# @date 2026-01-31

# Compiler and flags / 编译器和标志
CC = gcc
AR = ar
CFLAGS = -std=c11 -Wall -Wextra -O2 -Isrc
ARFLAGS = rcs

# Source files / 源文件
LIB_SOURCES = src/zuc256_core.c src/zuc256_stream.c src/zuc256_mac.c src/zuc256_modes.c
LIB_OBJECTS = $(LIB_SOURCES:.c=.o)

# Library output / 库输出
LIB_STATIC = libzuc256.a

# Test directory / 测试目录
TEST_DIR = tests

# Phony targets / 伪目标
.PHONY: all lib test clean help

# Default target: build library and tests / 默认目标：构建库和测试
all: lib
	@echo "Building tests..."
	@echo "编译测试..."
	$(MAKE) -C $(TEST_DIR)

# Build static library / 构建静态库
lib: $(LIB_STATIC)

$(LIB_STATIC): $(LIB_OBJECTS)
	@echo "Creating static library $@..."
	@echo "创建静态库 $@..."
	$(AR) $(ARFLAGS) $@ $^

# Compile source files to object files / 编译源文件为目标文件
%.o: %.c
	@echo "Compiling $<..."
	@echo "编译 $<..."
	$(CC) $(CFLAGS) -c $< -o $@

# Run all tests / 运行所有测试
test: all
	@echo "Running all tests..."
	@echo "运行所有测试..."
	$(MAKE) -C $(TEST_DIR) test

# Clean build artifacts / 清理构建产物
clean:
	@echo "Cleaning build artifacts..."
	@echo "清理构建产物..."
	rm -f $(LIB_OBJECTS) $(LIB_STATIC)
	$(MAKE) -C $(TEST_DIR) clean
	@echo "Clean complete"
	@echo "清理完成"

# Help target / 帮助目标
help:
	@echo "ZUC-256 Stream Cipher Implementation / ZUC-256 流密码实现"
	@echo ""
	@echo "Available targets / 可用目标:"
	@echo "  make          - Build library and tests / 编译库和测试"
	@echo "  make lib      - Build static library only / 仅编译静态库"
	@echo "  make test     - Run all tests / 运行所有测试"
	@echo "  make clean    - Remove build artifacts / 删除构建产物"
	@echo "  make help     - Show this help message / 显示此帮助信息"
	@echo ""
	@echo "Library output / 库输出: $(LIB_STATIC)"
	@echo "Test directory / 测试目录: $(TEST_DIR)/"
