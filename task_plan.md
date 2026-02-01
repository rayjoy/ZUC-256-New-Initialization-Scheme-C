# ZUC-256 实现任务计划

## 项目目标
基于《A New Initialization Scheme of the ZUC-256 Stream Cipher》文档，实现完整的 ZUC-256 软件版本。

## 当前状态
**执行阶段** - 准备开始代码实现

## 已完成工作

### 设计阶段 ✅
- [x] 头脑风暴讨论完成
- [x] 架构设计确认（四层结构：core/mac/modes/test）
- [x] 核心层设计确认（LFSR、FSM、S盒、di常量参数化）
- [x] MAC层设计确认（一次性接口、三组di常量）
- [x] 模式层设计确认（128-bit块、CBC/CFB/OFB）
- [x] 测试策略确认（文档测试向量+一致性测试）
- [x] 设计文档编写：docs/plans/2025-02-01-zuc256-design.md
- [x] 执行计划编写：docs/plans/2025-02-01-zuc256-implementation.md

## 待完成工作（18个任务）

### Phase 1: 核心层实现 (zuc256_core) ⏳
- [ ] 任务1: 创建 zuc256_core.h 头文件
- [ ] 任务2: 实现 S盒常量
- [ ] 任务3: 实现 LFSR 模运算函数
- [ ] 任务4: 实现 LFSR 反馈和更新函数
- [ ] 任务5: 实现比特重组
- [ ] 任务6: 实现 F函数和FSM
- [ ] 任务7: 实现 zuc256_init 初始化
- [ ] 任务8: 实现密钥流生成
- [ ] 任务9: 创建核心层单元测试

### Phase 2: MAC层实现 (zuc256_mac)
- [ ] 任务10: 创建 zuc256_mac.h 头文件
- [ ] 任务11: 实现 MAC算法（三组di常量）
- [ ] 任务12: 创建 MAC 单元测试

### Phase 3: 模式层实现 (zuc256_modes)
- [ ] 任务13: 创建 zuc256_modes.h 头文件
- [ ] 任务14: 实现 CBC 加密/解密
- [ ] 任务15: 实现 CFB/OFB 加密/解密
- [ ] 任务16: 创建模式层单元测试

### Phase 4: 集成测试
- [ ] 任务17: 创建 test_zuc256.c 主测试程序
- [ ] 任务18: 编译验证和最终测试

## 执行方式
使用 subagent-driven-development skill，每个任务派遣新子代理实现，用户在每个任务后确认。

## 设计参考
- [设计文档](docs/plans/2025-02-01-zuc256-design.md)
- [执行计划](docs/plans/2025-02-01-zuc256-implementation.md)
- [算法规范](A%20New%20Initialization%20Scheme%20of%20the%20ZUC-256.pdf)

## 下一步行动
等待用户确认开始任务1：创建 zuc256_core.h 头文件
