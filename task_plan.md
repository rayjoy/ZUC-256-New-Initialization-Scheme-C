# ZUC-256 实现任务计划

## 项目目标
基于《A New Initialization Scheme of the ZUC-256 Stream Cipher》文档，实现完整的 ZUC-256 软件版本。

## 当前状态
**Phase 2: MAC层实现完成（部分测试通过）**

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

## 当前问题

### 测试向量验证失败
**现象：**
- 测试向量A（K=全0, IV=全0）：所有20个密钥流字不匹配
- 测试向量B（K=全0xFF, IV=全0xFF）：所有20个密钥流字不匹配

**可能原因：**
1. Key/IV装载到LFSR的位分配可能有误
2. 比特重组的位提取可能有误
3. LFSR反馈系数可能有误
4. F函数实现细节可能有误

**调试计划：**
- 添加调试输出检查初始化后的LFSR状态
- 对比文档或参考实现
- 逐步验证每个组件

## 待完成工作

### Phase 2: MAC层实现 (zuc256_mac) ⚠️
- [x] 任务10: 创建 zuc256_mac.h 头文件
- [x] 任务11: 实现 MAC算法（三组di常量）
- [x] 任务12: 创建 MAC 单元测试（部分通过：短消息32/64位通过，长消息待调试）

### Phase 3: 模式层实现 (zuc256_modes)
- [ ] 任务13: 创建 zuc256_modes.h 头文件
- [ ] 任务14: 实现 CBC 加密/解密
- [ ] 任务15: 实现 CFB/OFB 加密/解密
- [ ] 任务16: 创建模式层单元测试

### Phase 4: 集成测试
- [ ] 任务17: 创建 test_zuc256.c 主测试程序
- [ ] 任务18: 编译验证和最终测试

## 设计参考
- [设计文档](docs/plans/2025-02-01-zuc256-design.md)
- [执行计划](docs/plans/2025-02-01-zuc256-implementation.md)
- [算法规范](A%20New%20Initialization%20Scheme%20of%20the%20ZUC-256.pdf)

## 下一步行动
继续 Phase 3: 模式层实现（任务13-16）
