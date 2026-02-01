# ZUC-256 实现进度日志

## 2025-02-01

### 已完成
1. **需求分析与头脑风暴**
   - 完整阅读 ZUC-256 文档
   - 确认算法参数：256-bit密钥、128-bit IV、48轮初始化
   - 确认三组di常量（用于不同MAC标签长度）
   - 确认测试向量（密钥流2组 + MAC 12组）

2. **架构设计**
   - 四层架构：core / mac / modes / test
   - 核心层di参数化设计（支持MAC不同常量）
   - MAC层一次性接口设计
   - 模式层128-bit块大小约定

3. **设计文档**
   - 创建 docs/plans/2025-02-01-zuc256-design.md
   - 包含完整API设计、算法流程、测试策略

4. **执行计划**
   - 创建 docs/plans/2025-02-01-zuc256-implementation.md
   - 拆分为18个详细任务

5. **核心层实现（任务1-8）**
   - ✅ zuc256_core.h - 头文件定义
   - ✅ S盒常量（S0[256], S1[256]）
   - ✅ LFSR模运算（mod_add_2p31m1, mod_2p31m1_fast）
   - ✅ LFSR反馈和更新（lfsr_feedback, lfsr_with_init_mode, lfsr_with_work_mode）
   - ✅ 比特重组（bit_reorganization）
   - ✅ F函数和FSM（s_layer, l1_transform, l2_transform, f_function）
   - ✅ zuc256_init（48轮初始化）
   - ✅ 密钥流生成（zuc256_generate_keystream, zuc256_clear）

### 当前状态
**Phase 3: 模式层实现完成（全部测试通过）**

模式层实现状态：
- CBC/CFB/OFB 三种模式全部实现
- 所有加密/解密一致性测试通过
- 零消息和多块消息测试通过

**下一步：** Phase 4: 集成测试

### 遇到的问题

#### 测试向量验证失败
**时间：** 2025-02-01
**现象：**
- 测试向量A（K=全0, IV=全0）：20个密钥流字全部不匹配
- 测试向量B（K=全0xFF, IV=全0xFF）：20个密钥流字全部不匹配

**示例错误输出：**
```
word[0] = 0xf607015e, expected 0x0234e932
word[1] = 0x1084cde5, expected 0xf0c22292
...
```

**可能原因分析：**
1. Key/IV装载到LFSR的位分配（当前：k1<<23 | d[i]<<16 | k2<<8 | iv1）
2. 比特重组的位提取（高16位+低15位组合）
3. LFSR反馈系数（2^15, 2^17, 2^21, 2^20, 1+2^8）
4. F函数实现细节（W1L||W2H的拼接方式）

**调试进展：**
- ✅ 已添加调试输出，确认48轮初始化后LFSR状态在变化
- ✅ 已验证L1/L2使用循环左移（符合文档符号≪定义）
- ✅ 已验证F函数W1L||W2H拼接方式
- ✅ 已验证比特重组使用低16位（符合文档sjL定义）

**当前错误输出（最新）：**
```
word[0] = 0x15bf60b6, expected 0x0234e932
word[1] = 0x1c69b0cf, expected 0xf0c22292
...
```

**问题已解决：**
- 发现F函数中W1L||W2H的位拼接实现有误
- 原实现：`(w1 & 0xFFFF) | (w2 & 0xFFFF0000)`
- 正确实现：`(w1 << 16) | (w2 >> 16)`
- 修复后两个测试向量全部通过

**验证输出：**
```
Testing Keystream A (K=0, IV=0)...
  PASS
Testing Keystream B (K=FF, IV=FF)...
  PASS
All core layer tests PASSED.
```

**下一步行动：**
- 进入 Phase 2: MAC层实现（已完成）
- 进入 Phase 3: 模式层实现（待开始）

### 技术决策记录
| 决策 | 选择 | 理由 |
|------|------|------|
| LFSR模运算 | 快速约简法 | 64-bit中间值友好 |
| S盒实现 | 硬编码查表 | 效率最高，代码清晰 |
| di常量 | 核心层参数化 | MAC层可切换不同常量 |
| MAC接口 | 一次性接口 | 简单可靠，符合测试需求 |
| 模式块大小 | 128-bit | 与5G标准对齐 |
| 执行方式 | executing-plans | 批量执行任务 |

### 待完成任务
- 全部完成！

---

## 2025-02-01（继续）

### Phase 3: 模式层实现完成

**已完成任务13-16：**
- ✅ 任务13: 创建 zuc256_modes.h 头文件（CBC/CFB/OFB 接口声明）
- ✅ 任务14: 实现 CBC 加密/解密（使用密钥流 XOR）
- ✅ 任务15: 实现 CFB/OFB 加密/解密
- ✅ 任务16: 创建模式层单元测试

### Phase 4: 集成测试完成 ✅

**已完成任务17-18：**
- ✅ 任务17: 创建 test_zuc256.c 统一测试程序
- ✅ 任务18: 编译验证和最终测试 - **全部 17 项测试通过**

**集成测试结果：**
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

**遇到的问题：**
- `zuc256_init` 参数错误：所有模式测试失败，报错"encryption failed"
- 原因：`zuc256_init` 需要有效的 d 参数，不能为 NULL
- 解决：添加 D_STREAM 常量数组并传入 zuc256_init

**项目总结：**
- ✅ 核心层：2/2 测试通过（密钥流A/B）
- ✅ MAC层：12/12 测试通过（4场景 × 3标签长度）
- ✅ 模式层：3/3 测试通过（CBC/CFB/OFB）
- **总计：17/17 测试全部通过**

---

## 2025-02-01（测试向量数据验证）

### 新增测试向量数据文件

**新增文件：**
- [zuc_256_test_data.txt](zuc_256_test_data.txt) - 测试向量数据文件
- [test_vector_data.c](test_vector_data.c) - 测试向量验证程序

**测试数据：**
```
明文：2265226500213BEA2005001500000100003C0005002D0A833500600004EBE64AFF
IV：070025AEE238017501935725E9DA1ADB
intKey：16EDDD1F041FE04531023FAB97684A75F49A670BAF05F247FA6D2F1C4A8160F5
encKey：03D1C35300A63F853BA6DA2E9FC2027226388540109857D26C6DF74CA5EE4150
密文：6C21D0798A22F89F6ED04527E42E01766E311F042505E77417E8B8BD95CD92C5F6
mac值：1C9A7C1859C26835
```

**测试结果：**
| 测试项 | 密钥 | 结果 |
|--------|------|------|
| 加密测试 | encKey | ✅ 密文匹配 |
| MAC测试 | intKey | ✅ MAC匹配 |
| 解密验证 | intKey | ✅ 成功 |

**关键发现：**
- encKey 用于流密码加密
- intKey 用于 MAC 生成
- 两者分离设计符合 5G 完整性保护架构
