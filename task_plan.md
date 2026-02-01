# ZUC-256 实现任务计划

## 项目目标
基于《A New Initialization Scheme of the ZUC-256 Stream Cipher》文档，实现完整的 ZUC-256 软件版本。

## 当前状态
**✅ 项目全部完成，所有测试通过**

## 已完成工作

### Phase 1: 核心层实现 (zuc256_core) ✅
- [x] 任务1: 创建 zuc256_core.h 头文件
- [x] 任务2: 实现 S盒常量
- [x] 任务3: 实现 LFSR 模运算函数
- [x] 任务4: 实现 LFSR 反馈和更新函数
- [x] 任务5: 实现比特重组
- [x] 任务6: 实现 F函数和FSM
- [x] 任务7: 实现 zuc256_init 初始化
- [x] 任务8: 实现密钥流生成

### Phase 1: 核心层测试 ✅
- [x] 任务9a: 使用 agent-browser 搜索 ZUC-256 参考实现进行对比
- [x] 任务9b: 使用 pdf skill 重新审查第49轮丢弃轮处理细节
- [x] 任务9c: 使用 systematic-debugging skill 系统性调试核心层
- [x] 任务9d: 验证测试向量A（K=全0, IV=全0）- PASS
- [x] 任务9e: 验证测试向量B（K=全0xFF, IV=全0xFF）- PASS

### Phase 2: MAC层实现 (zuc256_mac) ✅
- [x] 任务10: 创建 zuc256_mac.h 头文件
- [x] 任务11: 实现 MAC算法（三组di常量）
- [x] 任务12: 创建 MAC 单元测试 - **全部 12 组测试通过**

### Phase 3: 模式层实现 (zuc256_modes) ✅
- [x] 任务13: 创建 zuc256_modes.h 头文件
- [x] 任务14: 实现 CBC 加密/解密
- [x] 任务15: 实现 CFB/OFB 加密/解密
- [x] 任务16: 创建模式层单元测试 - **CBC/CFB/OFB 全部通过**

### Phase 4: 集成测试 ✅
- [x] 任务17: 创建 test_zuc256.c 主测试程序
- [x] 任务18: 编译验证和最终测试 - **全部 17 项测试通过**

## 技术总结

### 核心算法实现
- LFSR: 16个31-bit单元，GF(2^31-1)模运算
- FSM: R1/R2记忆单元，F函数（包含S盒和L1/L2线性变换）
- 比特重组: X0-X4 从 LFSR 状态提取
- 初始化: 48轮 + 1轮丢弃

### MAC 功能
- 支持 32/64/128-bit 标签长度
- 使用不同的 di 常量组合
- 按位处理消息，生成 L = ceil(l/32) + 2*t/32 个密钥流字

### 分组模式
- CBC: 密码块链模式
- CFB: 密码反馈模式
- OFB: 输出反馈模式
- 块大小: 128-bit (16字节)

## 文件结构
```
zuc256/
├── zuc256_core.h/c       # 核心算法
├── zuc256_mac.h/c        # MAC功能
├── zuc256_modes.h/c      # 分组模式
├── test_zuc256.c         # 集成测试
├── test_vector_data.c    # 测试向量验证
├── zuc_256_test_data.txt # 测试向量数据
├── CLAUDE.md             # 项目文档
├── progress.md           # 进度日志
└── findings.md           # 技术发现
```

## 测试结果
```
Core Layer:  2/2 PASS (密钥流A/B)
MAC Layer:   12/12 PASS (4场景 × 3标签长度)
Modes Layer: 3/3 PASS (CBC/CFB/OFB)
-----------------------------------
Total:       17/17 PASS ✅
```

## 下一步行动
项目已完成！可以进行代码审查或合并到主分支。

---

## 附加测试验证

### 测试向量数据文件 ✅
- [x] 创建 zuc_256_test_data.txt - 测试向量数据
- [x] 创建 test_vector_data.c - 测试向量验证程序
- [x] 验证 encKey 加密功能 - 密文匹配
- [x] 验证 intKey MAC 功能 - MAC 匹配
- [x] 验证解密一致性 - 成功

### 测试数据
```
明文（34字节）：2265226500213BEA2005001500000100003C0005002D0A833500600004EBE64AFF
IV（16字节）：070025AEE238017501935725E9DA1ADB
encKey：03D1C35300A63F853BA6DA2E9FC2027226388540109857D26C6DF74CA5EE4150
intKey：16EDDD1F041FE04531023FAB97684A75F49A670BAF05F247FA6D2F1C4A8160F5
期望密文：6C21D0798A22F89F6ED04527E42E01766E311F042505E77417E8B8BD95CD92C5F6
期望MAC：1C9A7C1859C26835
```
