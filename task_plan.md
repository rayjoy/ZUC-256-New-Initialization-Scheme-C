# 任务计划

**项目**：zuc256
**创建日期**：2026-02-01

## 目标
恢复并持久化当前工作现场，创建并维护计划/发现/进度文件，以便后续跟踪与决策。

## 阶段
1. 恢复规划文件（`task_plan.md`、`findings.md`、`progress.md`） — 完成
2. 汇总工作区状态并记录到 `findings.md` — 完成
3. 等待用户确认以继续下一步（例如运行测试或修改代码） — 完成
4. 将规划文件翻译为中文并保存 — 完成
5. 审查未提交代码，重构提交信息并完成提交（MAC 重构与流加密修正） — 完成
6. 运行测试套件并验证修复结果 — 待办

## 已创建/更新的文件
- task_plan.md
- findings.md
- progress.md
- src/zuc256_mac.c (via commit)
- src/zuc256_stream.c (via commit)
- tests/ (various files via commit)

## 备注
- 最新提交：`64bc5d6` "ZUC-256 MAC 重构与流加密字节序修正，同步更新测试向量"
- 临时文件已清理。

## 下一步（等待用户指示）
- 运行测试套件（例如 `make test` 或 `make -C tests`）
# Task Plan: ZUC-256 Stream Cipher Implementation
<!--
  WHAT: Complete C implementation of ZUC-256 stream cipher with MAC and block cipher modes
  WHY: Production-grade cryptographic library for ZUC-256 algorithm
  WHEN: Created 2026-01-31
-->

## Goal
实现基于《A New Initialization Scheme of the ZUC-256 Stream Cipher》文档的完整 C 语言版本，包括核心流密码、MAC 功能（32/64/128 位标签）、以及 CBC/CFB/OFB 加密模式封装，通过文档测试向量验证，达到工业级代码质量。

## Current Phase
Phase 6

## Phases

### Phase 1: Requirements & Design Confirmation
- [x] 理解用户需求和项目目标
- [x] 确认关键技术决策（通过头脑风暴）
- [x] 创建项目规划文件
- [x] 读取 ZUC-256 PDF 文档，提取算法细节
- [x] 确认测试向量和验证要求
- [x] 完成详细设计文档
- [x] 设计 128-bit IV 装载方案（保持标准算法结构）
- **Status:** complete

### Phase 2: Core Implementation - zuc256_core
- [x] 实现 zuc256_common.h（常量、宏、错误码）
- [x] 实现 zuc256_core.h（结构体定义、API 声明）
- [x] 实现 LFSR（初始化模式和工作模式）
- [x] 实现 BitReorganization（位重组）
- [x] 实现 FSM 和 F 函数（S 盒、L1/L2）
- [x] 实现密钥流生成核心逻辑
- [x] 实现 zuc256_init() 和 zuc256_generate_keystream()
- [x] **S 盘数据修正** - 已替换为正确的 sbox.txt 数据
- **Status:** complete

### Phase 3: Stream Encryption Interface
- [x] 实现 zuc256_stream.h（已存在）
- [x] 实现 zuc256_stream.c（详细注释，450+ 行）
- [x] 实现 zuc256_encrypt_stream()（完整参数验证）
- [x] 实现 zuc256_decrypt_stream()（委托给加密函数）
- [x] 支持原地加密（in/out 指针相同）
- [x] 创建测试文件 test_stream.c（6 个测试用例）
- [x] 创建 Makefile（统一构建系统）
- **关键决策**: 使用主机字节序（Decision A）
- **测试结果**: 6/6 测试通过
- **Status:** complete

### Phase 4: MAC Functionality
- [x] 实现 zuc256_mac.h（详细的接口声明和文档）
- [x] 实现 zuc256_mac.c（详细注释，600+ 行）
- [x] 实现增量式接口：zuc256_mac_init() / zuc256_mac_update() / zuc256_mac_final()
- [x] 实现一次性接口：zuc256_mac()
- [x] 支持 32/64/128 位标签
- [x] 实现按比特处理的消息输入（bit-level accumulation）
- [x] 创建测试文件 test_mac.c（10 个测试用例）
- [x] 更新 Makefile 支持 MAC 测试
- **关键决策**: 使用循环缓冲区保留最后 4 个密钥流字
- **测试结果**: 10/10 测试通过
- **Status:** complete

### Phase 5: Block Cipher Modes
- [x] 实现 zuc256_modes.h（详细的接口声明和文档）
- [x] 实现 zuc256_modes.c（详细注释，500+ 行）
- [x] 实现 CBC 模式（加密/解密，支持 IV 更新）
- [x] 实现 CFB 模式（加密/解密，加解密相同操作）
- [x] 实现 OFB 模式（加密/解密，完全对称）
- [x] 统一使用 16 字节分块（128 位块大小）
- [x] 创建测试文件 test_modes.c（8 个测试用例）
- [x] 更新 Makefile 支持分组模式测试
- **关键决策**: 基于 ZUC-256 流密码构建分组模式，每个块生成 16 字节密钥流
- **测试结果**: 8/8 测试通过
- **Status:** complete

### Phase 6: Testing & Verification
- [x] 重新生成测试向量（S 盒修正后）
- [x] 实现测试向量验证代码
- [x] Keystream 测试向量 A 验证（全零密钥和 IV）
- [x] Keystream 测试向量 B 验证（特定密钥和 IV）
- [x] 确定性验证（相同输入产生相同输出）
- [x] MAC 测试向量验证（32/64/128 位）
- [x] 性能测试（基本）
- **关键修复**: 修复 MAC 对短消息（<32 位）的处理 - 在 final 阶段额外生成密钥流字
- **测试结果**: 3/3 keystream 向量验证通过，3/3 MAC 向量验证通过
- **Status:** complete

### Phase 7: Documentation & Delivery
- [x] 创建根目录 Makefile
- [x] 编写 README.md 项目说明
- [x] API 文档注释（代码中已有详细注释）
- [x] 运行完整测试套件验证
- [x] 最终验证和交付
- **Status:** complete

## Key Questions
1. ~~LFSR 的 d0-d15 常量具体值是多少？~~ ✅ 已提取
2. ~~S 盒（S0、S1）的具体数据是什么？~~ ⚠️ **已从 ZUC-128 规范提取，但发现数据错误**
3. ~~初始化轮数具体是多少轮？~~ ✅ 已确认 48+1=49 轮
4. ~~如何调整 184-bit IV 装载逻辑到 128-bit？~~ ✅ 已确认方案 B（扩展式）
5. **Key/IV 的精确位级装载映射是什么？**← 待详细设计
6. L1/L2 变换的具体实现细节？← 待确认
7. MAC 的标签长度相关常量是什么？← 待提取
8. 测试向量的具体值是什么？← 待提取
9. **128-bit IV 版本的测试向量如何获取/调整？**← 需要讨论
10. **⚠️ S 盒数据替换计划？**← 正在使用 writing-plans skill 制定

## Decisions Made
| Decision | Rationale |
|----------|-----------|
| 工业级生产用途 | 需要严格错误处理、安全性考虑、性能优化 |
| MAC 提供两种接口 | 增量式底层实现，一次性接口封装，最大化灵活性 |
| 分组模式简化流模式 | 主要用 keystream XOR，避免复杂填充处理 |
| 详细错误码设计 | 返回 int，0 成功，负数错误码，便于调试 |
| C11 标准 | 提供更好的类型安全和现代语言特性 |
| 16 字节分块 | 128 位块大小，行业标准 |
| **IV 调整为 128-bit** | 应用场景需求，简化为标准 AES 块大小 |
| **方案 B：扩展式 IV** | 128-bit IV + 56-bit Key 扩展，保持熵水平 |
| **保持核心算法不变** | LFSR、F 函数、S 盒等严格遵循 PDF |
| **从 ZUC-128 规范获取 S 盒** | PDF 仅引用，S0/S1 与 ZUC-128 相同 |

## Errors Encountered
| Error | Attempt | Resolution |
|-------|---------|------------|
| CLAUDE_PLUGIN_ROOT 环境变量未设置 | 1 | 直接查找 skill 目录位置 |
| session-catchup.py 脚本路径问题 | 1 | 跳过，这是新项目无需恢复上下文 |
| **S 盘数据定义错误** | 1 | 用户发现 sbox.txt 包含正确数据；待使用 writing-plans skill 制定替换计划 |

## Notes
- 必须严格遵循 ZUC-256 文档的算法描述
- 常量（d0-d15、S 盒、L1/L2）必须与文档一致，不得擅自修改
- **⚠️ 重要**：2026-01-31 发现 S 盒数据定义错误
  - sbox.txt 包含正确的 S 盒数据
  - 需要替换 zuc256_common.h 中的 ZUC256_S0 和 ZUC256_S1
  - 替换后需重新运行所有测试
  - 需要重新生成 128-bit IV 版本的测试向量
- 重点是通过文档测试向量验证
- 代码优先级：正确性 > 清晰性 > 性能
- 避免核心循环中的 malloc/free 和 printf
