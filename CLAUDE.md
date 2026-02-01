# CLAUDE.md

本文件为 Claude Code (claude.ai/code) 提供在此代码库中工作的指导。

## 项目概述

基于论文《A New Initialization Scheme of the ZUC-256 Stream Cipher》的 ZUC-256 流密码 C 语言实现。这是一个面向工业用途的生产级加密库。

## 构建和测试命令

### 编译

```bash
# 编译库和所有测试
make

# 仅编译静态库
make lib

# 编译单个测试文件
gcc -o tests/test_xxx tests/test_xxx.c src/zuc256_core.c -Isrc

# 带调试信息编译
gcc -g -o tests/test_xxx tests/test_xxx.c src/zuc256_core.c -Isrc

# 优化编译
gcc -O2 -o tests/test_xxx tests/test_xxx.c src/zuc256_core.c -Isrc
```

### 运行测试

```bash
# 运行所有测试
make test

# 运行独立测试套件
./tests/test_lfsr           # LFSR 初始化测试
./tests/test_bru            # 位重组测试
./tests/test_f_function     # F 函数测试
./tests/test_lfsr_mode      # LFSR 工作模式测试
./tests/test_init_keystream # 完整初始化和密钥流生成测试
./tests/test_stream         # 流加密测试
./tests/test_mac            # MAC 测试
./tests/test_modes          # 分组模式测试

# 生成测试向量
./tests/generate_vectors
```

### 代码质量检查

```bash
# 检查编译警告
gcc -Wall -Wextra -o tests/test_xxx tests/test_xxx.c src/zuc256_core.c -Isrc

# 内存泄漏检测
valgrind --leak-check=full ./tests/test_xxx
```

## 代码架构

### 模块结构

```
src/
├── zuc256_common.h    # 常量、宏、错误码、S 盒、类型定义
├── zuc256_core.h      # 核心算法状态结构和 API
├── zuc256_core.c      # 核心算法实现（LFSR、BR、F 函数、密钥流生成）
├── zuc256_stream.h    # 流加密接口
├── zuc256_stream.c    # 流加密实现
├── zuc256_mac.h       # MAC 接口
├── zuc256_mac.c       # MAC 实现
├── zuc256_modes.h     # 分组密码模式接口
└── zuc256_modes.c     # CBC/CFB/OFB 模式实现
```

### 核心算法组件

ZUC-256 核心算法（[zuc256_core.c](src/zuc256_core.c)）包含：

1. **LFSR（线性反馈移位寄存器）**：16 个 31 位寄存器
   - `lfsr_init_base()` - 使用密钥和 d 常量进行基础装载
   - `lfsr_load_iv()` - IV 装载（**从标准 184-bit 调整为 128-bit**）
   - `zuc256_lfsr_mode_shift()` - 工作模式移位操作

2. **BitReorganization（位重组）**：从 LFSR 提取位生成 F 函数输入
   - `zuc256_bit_reorganization()` - 生成 X0, X1, X2, X3

3. **FSM（有限状态机）**：两个寄存器（R1, R2）由 F 函数更新
   - `zuc256_f_function()` - 使用 S 盒和 L1/L2 变换的非线性函数

4. **S 盒**：两个 256 字节替换表（S0, S1）
   - 数据来源：项目根目录的 [sbox.txt](sbox.txt)
   - 位于 [zuc256_common.h](src/zuc256_common.h) 中为 `ZUC256_S0[]` 和 `ZUC256_S1[]`

5. **密钥流生成**：主要 API
   - `zuc256_init()` - 49 轮初始化
   - `zuc256_generate_keystream()` - 生成 32 位密钥流字

### 关键定制：128-bit IV

**标准 ZUC-256**：256-bit 密钥 + 184-bit IV
**本实现**：256-bit 密钥 + 128-bit IV + 56-bit 密钥扩展

IV 装载逻辑使用"扩展方式"：
- IV 为 128 位（16 字节）
- Key[16..22] 提供 56 位扩展
- 保持 LFSR、F 函数、S 盒的标准算法结构

## 重要实现说明

### S 盒数据

[zuc256_common.h](src/zuc256_common.h) 中的 S 盒数据来自项目根目录的 [sbox.txt](sbox.txt)。如果算法输出不正确，请验证：
1. S 盒数据与 [sbox.txt](sbox.txt) 匹配
2. S 盒索引访问正确（0-255）

### 常量

- **LFSR d 常量**：在 [zuc256_common.h](src/zuc256_common.h) 中为 `ZUC256_D[16]`
- **字掩码**：`ZUC256_WORD_MASK = 0x7FFFFFFF`（31 位）
- **初始化轮数**：49 轮（48 标准轮 + 1 额外轮）
- **密钥大小**：32 字节（256 位）
- **IV 大小**：16 字节（128 位）

### 错误处理

函数返回值：
- 成功时返回 `ZUC256_SUCCESS (0)`
- 失败时返回负数错误码（在 [zuc256_common.h](src/zuc256_common.h) 中定义）

生产代码中务必检查返回值。

### 内存管理

- 核心算法中无动态分配
- 状态通过 `zuc256_state_t` 结构管理
- 使用后调用 `zuc256_state_clear()` 清零敏感数据

## 测试策略

### 测试结构

所有测试遵循统一模式：
```c
static int tests_passed = 0;
static int tests_failed = 0;

#define TEST_ASSERT(condition, test_name) \
    do { \
        if (condition) { \
            printf("  PASS: %s\n", test_name); \
            tests_passed++; \
        } else { \
            printf("  FAIL: %s\n", test_name); \
            tests_failed++; \
        } \
    } while(0)

int main(void) {
    // 测试代码
    printf("\nResults: %d passed, %d failed\n", tests_passed, tests_failed);
    return tests_failed > 0 ? 1 : 0;
}
```

### 测试向量文件

- [test_vectors_128bit_iv.txt](test_vectors_128bit_iv.txt) - 128-bit IV 版本的预期输出
- [tests/vectors/](tests/vectors/) - 额外测试向量存储
- S 盒更改后使用 [generate_vectors.c](tests/generate_vectors.c) 重新生成向量

## 必须执行的规则

1. 每个阶段完成时一定使用 planning-with-files skill 同步更新所有的规划文件（[task_plan.md](task_plan.md)、[findings.md](findings.md)、[progress.md](progress.md)）。
2. 每个阶段完成时一定使用 git 提交，以反映最新的代码状态和文档。git 提交的 message 使用中文描述所做的更改。
3. 添加代码注释，代码注释使用中文。

## 参考文档

- [A New Initialization Scheme of the ZUC-256.pdf](A New%20Initialization%20Scheme%20of%20the%20ZUC-256.pdf) - 算法规范
- [docs/algorithm-constants.md](docs/algorithm-constants.md) - 提取的算法常量
- [docs/sbox-reference.md](docs/sbox-reference.md) - S 盒数据文档
- [docs/plans/](docs/plans/) - 详细阶段计划
