# Task Plan: ZUC-256 Stream Cipher Implementation
<!--
  WHAT: Complete C implementation of ZUC-256 stream cipher with MAC and block cipher modes
  WHY: Production-grade cryptographic library for ZUC-256 algorithm
  WHEN: Created 2026-01-31
-->

## Goal
实现基于《A New Initialization Scheme of the ZUC-256 Stream Cipher》文档的完整 C 语言版本，包括核心流密码、MAC 功能（32/64/128 位标签）、以及 CBC/CFB/OFB 加密模式封装，通过文档测试向量验证，达到工业级代码质量。

## Current Phase
Phase 1

## Phases

### Phase 1: Requirements & Design Confirmation
- [x] 理解用户需求和项目目标
- [x] 确认关键技术决策（通过头脑风暴）
- [x] 创建项目规划文件
- [ ] 读取 ZUC-256 PDF 文档，提取算法细节
- [ ] 确认测试向量和验证要求
- [ ] 完成详细设计文档
- **Status:** in_progress

### Phase 2: Core Implementation - zuc256_core
- [ ] 实现 zuc256_common.h（常量、宏、错误码）
- [ ] 实现 zuc256_core.h（结构体定义、API 声明）
- [ ] 实现 LFSR（初始化模式和工作模式）
- [ ] 实现 BitReorganization（位重组）
- [ ] 实现 FSM 和 F 函数（S 盒、L1/L2）
- [ ] 实现密钥流生成核心逻辑
- [ ] 实现 zuc256_init() 和 zuc256_generate_keystream()
- **Status:** pending

### Phase 3: Stream Encryption Interface
- [ ] 实现 zuc256_stream.h/c
- [ ] 实现 zuc256_encrypt_stream()
- [ ] 实现 zuc256_decrypt_stream()
- [ ] 支持原地加密（in/out 指针相同）
- **Status:** pending

### Phase 4: MAC Functionality
- [ ] 实现 zuc256_mac.h/c
- [ ] 实现增量式接口：init/update/final
- [ ] 实现一次性接口：zuc256_mac()
- [ ] 支持 32/64/128 位标签
- [ ] 实现按比特处理的消息输入
- **Status:** pending

### Phase 5: Block Cipher Modes
- [ ] 实现 zuc256_modes.h/c
- [ ] 实现 CBC 模式（加密/解密）
- [ ] 实现 CFB 模式（加密/解密）
- [ ] 实现 OFB 模式（加密/解密）
- [ ] 统一使用 16 字节分块
- **Status:** pending

### Phase 6: Testing & Verification
- [ ] 实现测试向量验证代码
- [ ] Keystream 测试向量 A 验证
- [ ] Keystream 测试向量 B 验证
- [ ] MAC 测试向量验证（32/64/128 位）
- [ ] 自定义测试用例（加解密一致性）
- [ ] 性能测试（基本）
- **Status:** pending

### Phase 7: Documentation & Delivery
- [ ] 创建 Makefile
- [ ] 添加代码注释和文档
- [ ] 编写编译与运行说明
- [ ] 代码审查和质量检查
- [ ] 最终验证和交付
- **Status:** pending

## Key Questions
1. ~~LFSR 的 d0-d15 常量具体值是多少？~~（需从 PDF 提取）
2. ~~S 盒（S0、S1）的具体数据是什么？~~（需从 PDF 提取）
3. ~~初始化轮数具体是多少轮？~~（需从 PDF 提取）
4. **如何调整 184-bit IV 装载逻辑到 128-bit？**← 需要设计
5. ~~MAC 的标签长度相关常量是什么？~~（需从 PDF 提取）
6. ~~测试向量的具体值是什么？~~（需从 PDF 提取）
7. **128-bit IV 版本的测试向量如何获取/调整？**← 需要讨论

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
| **保持核心算法不变** | LFSR、F 函数、S 盒等严格遵循 PDF |

## Errors Encountered
| Error | Attempt | Resolution |
|-------|---------|------------|
| CLAUDE_PLUGIN_ROOT 环境变量未设置 | 1 | 直接查找 skill 目录位置 |
| session-catchup.py 脚本路径问题 | 1 | 跳过，这是新项目无需恢复上下文 |

## Notes
- 必须严格遵循 ZUC-256 文档的算法描述
- 常量（d0-d15、S 盒、L1/L2）必须与文档一致，不得擅自修改
- 重点是通过文档测试向量验证
- 代码优先级：正确性 > 清晰性 > 性能
- 避免核心循环中的 malloc/free 和 printf
