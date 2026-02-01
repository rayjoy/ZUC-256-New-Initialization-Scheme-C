# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## 项目概述

ZUC-256 流密码的 C 语言软件实现，基于《A New Initialization Scheme of the ZUC-256 Stream Cipher》文档。支持 256-bit 密钥、128-bit IV、48轮初始化，提供密钥流生成、MAC（32/64/128-bit标签）和分组模式（CBC/CFB/OFB）功能。

## 代码架构

项目采用四层架构：

```
test_zuc256.c          # 应用层：测试向量验证、集成测试
    ├── zuc256_core    # 核心层：密钥流生成、LFSR、FSM、比特重组
    ├── zuc256_mac     # 功能层：MAC生成（三组di常量）
    └── zuc256_modes   # 模式层：CBC/CFB/OFB（128-bit块）
```

### 核心层 (zuc256_core)
- **数据结构**: `zuc256_ctx` 包含 16个31-bit LFSR单元、R1/R2记忆单元
- **关键算法**: GF(2³¹-1)模运算、比特重组、F函数、S盒查表
- **API**: `zuc256_init()`, `zuc256_generate_keystream()`, `zuc256_clear()`
- **设计要点**: di常量通过参数传入（非硬编码），使MAC层可切换不同常量

### MAC层 (zuc256_mac)
- **三组di常量**: 标准流加密、32-bit标签、64-bit标签、128-bit标签各使用不同常量
- **算法**: 按位处理消息，生成 L = ceil(l/32) + 2*t/32 个密钥流字
- **API**: `zuc256_mac()` 一次性接口

### 模式层 (zuc256_modes)
- **块大小**: 128-bit (16字节)，与5G/3GPP标准对齐
- **约束**: 数据长度必须是16的倍数，调用方负责填充

## 常用命令

### 编译
```bash
gcc -std=c11 -Wall -Wextra -O2 \
    zuc256_core.c zuc256_mac.c zuc256_modes.c test_zuc256.c \
    -o test_zuc256
```

### 运行测试
```bash
./test_zuc256
```

预期输出（全部通过）:
```
All ZUC-256 tests passed.
```

## 关键实现细节

### LFSR 模运算（GF(2³¹-1)）
- 模数: 0x7FFFFFFF
- 快速约简: `(x & 0x7FFFFFFF) + (x >> 31)`，结果若≥模数则再减模数
- 零值处理: 计算结果为0时必须替换为 2³¹-1

### 比特重组
从16个31-bit LFSR单元提取4个32-bit字：
- X0 = s15[30:15] || s14[14:0]  （高16位拼低15位，低位补0到16位）
- X1 = s11[14:0] || s9[30:15]
- X2 = s7[14:0] || s5[30:15]
- X3 = s2[14:0] || s0[30:15]

### 测试向量验证
必须通过的文档测试向量：
1. **密钥流A**: K=全0, IV=全0，验证前20个32-bit字
2. **密钥流B**: K=全0xFF, IV=全0xFF，验证前20个32-bit字
3. **MAC测试**: 4种场景(K/IV组合) × 3种标签长度(32/64/128-bit) = 12组

## 开发规则

1. **规划文件**: 每个阶段完成时更新 `task_plan.md`, `findings.md`, `progress.md`
2. **Git提交**: 每个阶段完成时提交，使用中文描述更改
3. **代码注释**: 使用中文注释
4. **安全**: 敏感数据（key、内部状态）使用后立即 `memset` 清零

## AI辅助开发

1. 可以使用agent-browser skill 访问网络
2. 可以使用pdf skill 操作pdf

## 参考文档

- [设计文档](docs/plans/2025-02-01-zuc256-design.md) - 完整API设计和算法流程
- [A New Initialization Scheme of the ZUC-256.pdf](A%20New%20Initialization%20Scheme%20of%20the%20ZUC-256.pdf) - 算法规范和测试向量

## 当前状态

**全部实现已完成，所有测试通过。**

已完成文件：
- [zuc256_core.h/c](zuc256_core.c) - 核心算法（密钥流生成、LFSR、FSM、比特重组）
- [zuc256_mac.h/c](zuc256_mac.c) - MAC功能（32/64/128-bit标签）
- [zuc256_modes.h/c](zuc256_modes.c) - 分组模式（CBC/CFB/OFB）
- [test_zuc256.c](test_zuc256.c) - 统一测试程序

测试结果：
```
========================================
       ZUC-256 Integration Tests
========================================

Core Layer (Keystream):
  Keystream A (K=0, IV=0)... PASS
  Keystream B (K=FF, IV=FF)... PASS

MAC Layer:
  MAC1 (K=0,IV=0,100x0x00)/32-bit... PASS
  MAC1 (K=0,IV=0,100x0x00)/64-bit... PASS
  MAC1 (K=0,IV=0,100x0x00)/128-bit... PASS
  MAC2 (K=0,IV=0,1000x0x11)/32-bit... PASS
  MAC2 (K=0,IV=0,1000x0x11)/64-bit... PASS
  MAC2 (K=0,IV=0,1000x0x11)/128-bit... PASS
  MAC3 (K=FF,IV=FF,100x0x00)/32-bit... PASS
  MAC3 (K=FF,IV=FF,100x0x00)/64-bit... PASS
  MAC3 (K=FF,IV=FF,100x0x00)/128-bit... PASS
  MAC4 (K=FF,IV=FF,1000x0x11)/32-bit... PASS
  MAC4 (K=FF,IV=FF,1000x0x11)/64-bit... PASS
  MAC4 (K=FF,IV=FF,1000x0x11)/128-bit... PASS

Modes Layer:
  CBC... PASS
  CFB... PASS
  OFB... PASS

========================================
All ZUC-256 tests PASSED.
```
