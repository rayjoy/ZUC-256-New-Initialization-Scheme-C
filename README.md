# ZUC-256 Stream Cipher Implementation

基于《A New Initialization Scheme of the ZUC-256 Stream Cipher》的完整 C 语言实现。

Complete C implementation of ZUC-256 stream cipher based on "A New Initialization Scheme of the ZUC-256 Stream Cipher".

## 功能特性 / Features

- ✅ **核心算法**：完整的 ZUC-256 流密码核心实现
- ✅ **流加密**：高效的数据加密/解密接口
- ✅ **MAC 功能**：支持 32/64/128 位标签的消息认证
- ✅ **分组模式**：CBC/CFB/OFB 三种分组密码模式
- ✅ **生产级质量**：完善的错误处理、详细注释、全面测试

## 编译 / Building

### 要求 / Requirements

- GCC 或兼容的 C11 编译器
- Make 工具

### 快速开始 / Quick Start

```bash
# 编译库和所有测试
# Build library and all tests
make

# 运行所有测试
# Run all tests
make test

# 仅编译静态库
# Build static library only
make lib

# 清理构建产物
# Clean build artifacts
make clean
```

## 使用示例 / Usage Examples

### 流加密 / Stream Encryption

```c
#include "src/zuc256_stream.h"

uint8_t key[32] = {0};  // 256-bit key / 256 位密钥
uint8_t iv[16] = {0};   // 128-bit IV / 128 位初始化向量
uint8_t plaintext[64] = "Hello World!";
uint8_t ciphertext[64];

// 加密 / Encrypt
zuc256_encrypt_stream(key, iv, plaintext, ciphertext, 64);

// 解密 / Decrypt
zuc256_decrypt_stream(key, iv, ciphertext, plaintext, 64);
```

### MAC 计算 / MAC Computation

```c
#include "src/zuc256_mac.h"

uint8_t key[32] = {0};
uint8_t iv[16] = {0};
uint8_t message[32] = "Message to authenticate";
uint8_t tag[16];  // 128-bit tag / 128 位标签

// 一次性接口 / One-shot interface
zuc256_mac(key, iv, message, 256, tag, 128);
```

### 分组模式 / Block Cipher Modes

```c
#include "src/zuc256_modes.h"

uint8_t key[32] = {0};
uint8_t iv[16] = {0};
uint8_t plaintext[32];  // 必须是 16 的倍数 / Must be multiple of 16
uint8_t ciphertext[32];

// CBC 模式 / CBC mode
zuc256_encrypt_cbc(key, iv, plaintext, ciphertext, 32);
zuc256_decrypt_cbc(key, iv, ciphertext, plaintext, 32);
```

## 测试 / Tests

项目包含全面的测试套件：

The project includes a comprehensive test suite:

| 测试类型 | 测试数量 | 通过率 |
|---------|---------|--------|
| 核心算法测试 | 39 | 100% |
| 流加密测试 | 6 | 100% |
| MAC 测试 | 10 | 100% |
| 分组模式测试 | 8 | 100% |
| 测试向量验证 | 6 | 100% |
| 性能基准测试 | 7 | 100% |
| **总计** | **76** | **100%** |

运行特定测试：

```bash
cd tests

# 编译并运行单个测试
# Compile and run specific test
make test_stream
./test_stream

# 编译并运行所有测试
# Compile and run all tests
make test
```

## 性能 / Performance

在 Linux x86_64 平台上的性能基准（GCC C11，O0 优化）：

Performance benchmarks on Linux x86_64 (GCC C11, O0 optimization):

| 操作 | 性能 |
|------|------|
| 初始化 | ~3.70 µs |
| 密钥流生成 | ~297 ns/16 字节 |
| 流加密 | ~4.1 MB/s |
| MAC 计算 | ~4.5 µs |
| 分组模式 | ~0.7 MB/s |

## 项目结构 / Project Structure

```
zuc256/
├── src/                    # 源代码 / Source code
│   ├── zuc256_common.h     # 常量、宏、错误码 / Constants, macros, error codes
│   ├── zuc256_core.h       # 核心算法接口 / Core algorithm interface
│   ├── zuc256_core.c       # 核心算法实现 / Core algorithm implementation
│   ├── zuc256_stream.h     # 流加密接口 / Stream encryption interface
│   ├── zuc256_stream.c     # 流加密实现 / Stream encryption implementation
│   ├── zuc256_mac.h        # MAC 接口 / MAC interface
│   ├── zuc256_mac.c        # MAC 实现 / MAC implementation
│   ├── zuc256_modes.h      # 分组模式接口 / Block cipher modes interface
│   └── zuc256_modes.c      # 分组模式实现 / Block cipher modes implementation
│
├── tests/                  # 测试代码 / Test code
│   ├── test_*.c           # 各种测试程序 / Various test programs
│   ├── Makefile           # 测试构建文件 / Test build file
│   └── results/           # 测试结果 / Test results
│
├── docs/                   # 文档 / Documentation
│   └── algorithm-constants.md
│
├── Makefile               # 主构建文件 / Main build file
├── README.md              # 项目说明 / Project description
└── task_plan.md           # 项目规划 / Project plan
```

## API 文档 / API Documentation

详细的 API 文档请参阅各头文件。

See header files for detailed API documentation:

- [zuc256_core.h](src/zuc256_core.h) - 核心算法 / Core algorithm
- [zuc256_stream.h](src/zuc256_stream.h) - 流加密 / Stream encryption
- [zuc256_mac.h](src/zuc256_mac.h) - 消息认证 / Message authentication
- [zuc256_modes.h](src/zuc256_modes.h) - 分组模式 / Block cipher modes

## 安全说明 / Security Notes

- 本实现仅用于教育和研究目的。
- 生产环境使用前，请进行独立的安全审计。
- 密钥和敏感数据使用后应妥善清理。

This implementation is for educational and research purposes only.
Independent security audit is required before production use.
Keys and sensitive data should be properly cleared after use.

## 许可证 / License

本项目遵循学术研究标准使用规范。

This project follows academic research standard usage practices.

## 参考文献 / References

1. "A New Initialization Scheme of the ZUC-256 Stream Cipher"
2. ZUC-128 Stream Cipher Specification (for S-box reference)

## 作者 / Authors

- Implementation: Claude Code & Human Collaboration
- Date: 2026-01-31

## 版本历史 / Version History

- **v1.0** (2026-01-31) - 初始版本 / Initial release
  - 完整核心算法实现 / Complete core algorithm
  - 流加密、MAC、分组模式 / Stream, MAC, block cipher modes
  - 76 个测试全部通过 / All 76 tests passing
