# Makefile for ZUC-256 tests
# ZUC-256 测试的 Makefile
#
# This Makefile compiles and runs all ZUC-256 test programs.
# 此 Makefile 编译和运行所有 ZUC-256 测试程序。
#
# Usage / 用法:
#   make          - Build all tests / 编译所有测试
#   make test     - Build and run all tests / 编译并运行所有测试
#   make test_X   - Build specific test / 编译特定测试
#   make clean    - Remove build artifacts / 删除构建产物

# Compiler and flags / 编译器和标志
CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -I../src
LDFLAGS =

# Test executables / 测试可执行文件
# All test programs to build / 要构建的所有测试程序
TESTS = test_compile test_lfsr test_bru test_f_function test_lfsr_mode test_init_keystream test_stream test_mac test_modes test_vectors_verify test_performance test_mac_vectors

# Source files for stream test / 流测试的源文件
STREAM_SOURCES = test_stream.c ../src/zuc256_stream.c ../src/zuc256_core.c

# Source files for MAC test / MAC 测试的源文件
MAC_SOURCES = test_mac.c ../src/zuc256_mac.c ../src/zuc256_core.c

# Source files for modes test / 分组模式测试的源文件
MODES_SOURCES = test_modes.c ../src/zuc256_modes.c ../src/zuc256_core.c

# Source files for core tests / 核心测试的源文件
CORE_SOURCES = ../src/zuc256_core.c

# Source files for generate_vectors / 生成测试向量的源文件
GENVEC_SOURCES = generate_vectors.c ../src/zuc256_core.c ../src/zuc256_mac.c

# Default target: build all tests / 默认目标：构建所有测试
all: $(TESTS)

# Test target: build and run all tests / 测试目标：编译并运行所有测试
test: $(TESTS)
	@echo "Running all tests..."
	@echo "运行所有测试..."
	@echo ""
	@for test in $(TESTS); do \
		echo "Running $$test..."; \
		./$$test || exit 1; \
	done
	@echo ""
	@echo "All tests passed!"
	@echo "所有测试通过！"

# Generate vectors test / 生成测试向量
generate_vectors: $(GENVEC_SOURCES)
	$(CC) $(CFLAGS) -o $@ $(GENVEC_SOURCES)

# Pattern rule for building test programs / 构建测试程序的模式规则
test_compile: test_compile.c
	$(CC) $(CFLAGS) -o $@ $<

test_lfsr: test_lfsr.c $(CORE_SOURCES)
	$(CC) $(CFLAGS) -o $@ $^

test_bru: test_bru.c $(CORE_SOURCES)
	$(CC) $(CFLAGS) -o $@ $^

test_f_function: test_f_function.c $(CORE_SOURCES)
	$(CC) $(CFLAGS) -o $@ $^

test_lfsr_mode: test_lfsr_mode.c $(CORE_SOURCES)
	$(CC) $(CFLAGS) -o $@ $^

test_init_keystream: test_init_keystream.c $(CORE_SOURCES)
	$(CC) $(CFLAGS) -o $@ $^

# Stream test requires stream implementation / 流测试需要流实现
test_stream: $(STREAM_SOURCES)
	$(CC) $(CFLAGS) -o $@ $(STREAM_SOURCES)

# MAC test requires MAC implementation / MAC 测试需要 MAC 实现
test_mac: $(MAC_SOURCES)
	$(CC) $(CFLAGS) -o $@ $(MAC_SOURCES)

# Modes test requires modes implementation / 分组模式测试需要分组模式实现
test_modes: $(MODES_SOURCES)
	$(CC) $(CFLAGS) -o $@ $(MODES_SOURCES)

# Vectors verification test requires only core / 向量验证测试只需要核心实现
test_vectors_verify: test_vectors_verify.c $(CORE_SOURCES)
	$(CC) $(CFLAGS) -o $@ $^

# Performance test requires all modules / 性能测试需要所有模块
PERF_SOURCES = test_performance.c ../src/zuc256_stream.c ../src/zuc256_mac.c ../src/zuc256_modes.c ../src/zuc256_core.c
test_performance: $(PERF_SOURCES)
	$(CC) $(CFLAGS) -o $@ $(PERF_SOURCES)

# MAC vectors test requires MAC module / MAC 向量测试需要 MAC 模块
MACVEC_SOURCES = test_mac_vectors.c ../src/zuc256_mac.c ../src/zuc256_core.c
test_mac_vectors: $(MACVEC_SOURCES)
	$(CC) $(CFLAGS) -o $@ $(MACVEC_SOURCES)

# Clean build artifacts / 清理构建产物
clean:
	rm -f $(TESTS) *.o
	@echo "Cleaned build artifacts"
	@echo "已清理构建产物"

# Individual test targets for convenience / 便于使用的单独测试目标
.PHONY: test_stream_only
test_stream_only: test_stream
	./test_stream
