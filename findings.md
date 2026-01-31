# Findings & Decisions - ZUC-256 Implementation
<!--
  WHAT: Knowledge base for ZUC-256 implementation
  WHY: Persistent storage of requirements, decisions, and discoveries
  WHEN: Update after ANY discovery (2-Action Rule)
-->

## Important Algorithm Adjustment
**标准 ZUC-256 vs 我们的实现**:
- 标准 ZUC-256: 256-bit Key + **184-bit IV**（23 字节）
- 我们的实现: 256-bit Key + **128-bit IV**（16 字节）← 应用场景需求

**✅ 已确认方案 B（扩展式）**:
- IV: 128 位（16 字节）
- Key 扩展: 用 Key[16..22] 填充剩余 56 位（7 字节）
- 总输入: 256-bit Key + 128-bit IV + 56-bit Key扩展 = 440 位有效输入
- 剩余 LFSR 空间: 496 - 440 = 56 位，用文档指定的填充方式

**具体装载策略**（已确定）:
- **保持标准 ZUC-256 的 LFSR 初始化流程不变**
- **Key 字分割**: 32 字节分为 16 个 16-bit 字 k_0..k_15（大端序）
- **IV 字分割**: 16 字节分为 8 个 16-bit 字 IV_0..IV_7（大端序）
- **Key 扩展字**: 使用 Key[16..23] 作为 IV_8..IV_10（56 bits 用于扩展）
- **LFSR 初始化**:
  - Step 1: s[i] = k_i || d_i（基础装载）
  - Step 2: s[15] |= (IV_0 << 8) | IV_1（IV 装入 s_15 高位）
  - Step 3: s[i] = (s[i] + IV_{i+2}) mod (2^31 - 1)（i = 0..10）
- **剩余**: s[11..14] 只做基础装载，不加 IV

**核心原则**:
- 保持 PDF 文档的核心算法（LFSR、F 函数、S 盒等）不变
- 修改 IV 装载逻辑：简化为 128 位（16 字节）
- 使用 Key 的最后 7 字节作为 IV 扩展，保持熵水平

## Requirements
<!-- Captured from user request -->
基于《A New Initialization Scheme of the ZUC-256 Stream Cipher》文档，实现：

### 核心功能
1. **ZUC-256 流密码核心**
   - 496 位 LFSR 结构与初始化方案
   - 常量 d0-d15、key/IV 装载方式、初始化轮数
   - BitReorganization（位重组）
   - FSM 及 F 函数（R1、R2、S 盒 S0/S1、L1/L2 变换）
   - 密钥流生成（每次输出 32 位字）

2. **流式加密接口**
   - 基于 keystream 的加密/解密
   - out[i] = in[i] XOR keystream[i]
   - 支持原地加密

3. **MAC 功能**
   - 支持 32/64/128 位标签
   - 增量式接口（init/update/final）
   - 一次性接口（单次调用）
   - 按比特处理消息

4. **分组模式**
   - CBC、CFB、OFB 模式
   - 基于 ZUC-256 keystream 封装
   - 16 字节块大小（128 位）
   - 简化流模式实现

### 质量要求
- **平台**: Linux x86_64
- **编译器**: gcc 或 clang
- **C 标准**: C11
- **代码风格**: 清晰、注释充分、避免未定义行为
- **安全性**: 边界检查、敏感数据清零
- **性能**: 避免核心循环中的性能杀手

### 测试要求
- **Keystream 测试向量**
  - 向量 A: 密钥全 0，IV 全 0，验证前 20 个 32 位字
  - 向量 B: 密钥全 0xFF，IV 特定值，验证前 20 个 32 位字

- **MAC 测试向量**
  - 四组场景（密钥全 0/全 FF，消息 0x00/0x11 重复）
  - 验证 32/64/128 位标签

- **测试文件**: test_zuc256.c，包含 main()，自动验证所有向量

## Research Findings
<!-- Key discoveries during exploration -->
- 项目目录已有 ZUC-256 PDF 文档
- 这是一个新项目，目前没有代码文件
- 用户确认：工业/生产使用，需要严格错误处理
- **算法常量提取完成**：
  - LFSR d0-d15: 16 个 7-bit 常量
  - S0/S1 盒: 各 256 字节，从 ZUC-128 规范获取
  - L1/L2 矩阵: 4x4 MDS 矩阵（与 ZUC-128 相同）
  - 初始化轮数: 48 + 1 = 49 轮
- **IV 调整方案确认**: 方案 B（128-bit IV + 56-bit Key 扩展）
- PDF 文档未包含完整的 S 盒和测试向量数据，需要从其他来源补充

## Technical Decisions
<!-- Decisions made with rationale -->
| Decision | Rationale |
|----------|-----------|
| **项目用途**: 工业级生产 | 需要严格错误处理、安全性考虑、性能优化、稳定 API |
| **MAC 接口**: 增量式 + 一次性 | 增量接口底层实现，一次性接口封装，最大化灵活性 |
| **分组模式**: 简化流模式 | 主要用 keystream XOR，避免复杂填充处理 |
| **错误处理**: 详细错误码 | 返回 int，0 成功，负数错误码，提供错误描述函数 |
| **C 标准**: C11 | 更好的类型安全、现代语言特性、广泛支持 |
| **块大小**: 16 字节 | 128 位块大小，行业标准，与 AES 一致 |
| **模块划分**: 5 个独立模块 | 清晰的关注点分离，便于维护和测试 |
| **一次性和原地加密**: 支持 | 优化内存使用，提高 API 灵活性 |

## Issues Encountered
<!-- Errors and how they were resolved -->
| Issue | Resolution |
|-------|------------|
| CLAUDE_PLUGIN_ROOT 未设置 | 直接查找 skill 目录，使用绝对路径访问模板 |

## Resources
<!-- URLs, file paths, API references -->
- ZUC-256 规范文档: `/home/ray/source/zuc256/A New Initialization Scheme of the ZUC-256.pdf`
- 项目根目录: `/home/ray/source/zuc256/`
- Planning 模板: `~/.claude/skills/planning-with-files/templates/`

## Visual/Browser Findings
<!-- CRITICAL: Update after every 2 view/browser operations -->
<!-- 暂无 - 尚未读取 PDF 或浏览资源 -->

## To Extract from PDF
<!-- 需要从 ZUC-256 PDF 文档提取的算法细节 -->
- [x] d0-d15 常量值 → 已提取到 docs/algorithm-constants.md
- [x] S 盒（S0、S1）数据 → ⚠️ **已从 ZUC-128 规范提取，但发现数据错误**
  - 原数据来源：ZUC-128 规范（可能来源不准确）
  - 正确数据来源：sbox.txt（用户提供）
  - 状态：待替换 zuc256_common.h 中的数据
- [x] L1、L2 线性变换矩阵 → 已提取 4x4 MDS 矩阵
- [x] 初始化轮数 → 已确认：48+1=49 轮
- [x] Key/IV 装载方式细节 → 已设计 128-bit IV 装载方案
- [x] Keystream 测试向量 A 和 B → 已提取（标准 184-bit IV 版本）
- [x] MAC 测试向量（四组场景）→ 已提取，可直接使用
- [x] MAC 标签长度相关常量 → N = 4（对所有标签长度）
- [x] 消息按比特处理的具体规则 → 按比特追加到 32-bit 字

---
*Update this file after every 2 view/browser operations*
*This prevents visual information from being lost*

## S 盒数据问题（Critical Discovery - 2026-01-31）

**问题发现**:
- 用户发现 src/zuc256_common.h 中的 S 盒数据定义不正确
- `/home/ray/source/zuc256/sbox.txt` 包含正确的 S 盒数据

**S 盒对比**:
- 当前 zuc256_common.h: S0[15] = 0xC5, S1[1] = 0xC6
- sbox.txt: S0[15] = 0xcb, S1[1] = 0xc2
- 几乎全部 256 字节都不同

**数据来源**:
- sbox.txt 格式（修复后）:
  ```c
  u8 S0[256] = {
  0x3e,0x72,0x5b,0x47,0xca,0xe0,0x00,0x33,0x04,0xd1,0x54,0x98,0x09,0xb9,0x6d,0xcb,
  // ... (256 bytes total)
  ```

**用户决策**:
- ✅ 选择 **Option A**：使用 sbox.txt 的 S 盒数据
- 需要替换 zuc256_common.h 中的 ZUC256_S0 和 ZUC256_S1 数组
- 需要重新运行所有测试并生成新的测试向量

**影响范围**:
- 所有使用 F 函数的输出都会改变
- 密钥流生成结果会完全不同
- 当前 39 个通过测试可能会失败
- 需要重新生成 128-bit IV 版本的测试向量

