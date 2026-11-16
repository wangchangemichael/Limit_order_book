# Low-Latency Matching Engine (LLME)

## 项目目标

使用 C++20 构建价格优先、时间优先的限价订单簿与撮合引擎。
正确性第一、可测量性第二、速度第三。性能数据将在建立可复现基准后报告。

## 非目标

不连接真实交易所，不处理真实资金。当前不实现策略研究、回测平台或分布式撮合。

## 当前状态

阶段 1 已实现基础领域模型和单价格档位：

- `OrderId`、`Price`、`Quantity` 强类型及数量的安全加减。
- 限价订单的创建、数量校验、部分成交和完全成交状态更新。
- 同方向、同价格的 `PriceLevel`：FIFO 尾插、队首查询、按 ID 撤单、队首一次成交，以及累计剩余量维护。
- 新增限价与撤单命令的 `variant` 声明和访问器，公共输入信息结构，以及撤单成功／失败事件生成。
- 当前源码包含 61 个 GoogleTest 运行时测试（含 1 个框架冒烟测试）和 5 条编译期断言。

尚未实现双边订单簿、自动选择对手单、跨价格档位撮合、全局历史 ID 去重、输入序号连续性校验、外部输入解析器或 Market 订单处理。
现有命令包装结构只保存序号和时间戳；不会自行执行序号校验。

[撮合规则初稿](docs/matching_rules.md) 描述系统目标行为，其中双边及跨价格撮合仍为计划规则。
[阶段 1 设计决定](docs/design-decisions.md) 记录类型约束、输入边界、当前复杂度和后续实现事项。

### Debian 验证范围

代码在 macOS 上编写，经 GitHub 同步到 Debian 构建、运行和测试。
当前开发验证环境记录为 macOS Sequoia 15.7.4、Debian（Linux 内核 6.1.0-52-amd64）；内核版本不是 Debian 发行版版本。

GitHub Actions 使用自托管 Debian x64 runner，配置 Debug、Release、ASan/UBSan、TSan 四类构建和测试任务。
开发过程中这些任务已运行通过。
验证范围是当前领域类型、单档位及撤单处理测试，不代表双边撮合、性能或并发管线已得到验证。
当前没有并发管线，TSan 通过也不能作为未来并发代码无数据竞争的证明。

在 Debian 仓库根目录执行，例如：

```bash
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

其他入口分别为 `release`、`asan-ubsan`、`tsan`，替换三条命令中的预设名即可。
需要 CMake 3.21 或更高版本、支持 C++20 的 GCC/Clang 和 Make；首次配置会从 GitHub 获取固定版本的 GoogleTest。

## 后续计划

阶段 1 文档收尾后，根据阶段 2 的具体计划实现双边订单簿和基础撮合。
后续依次完善参考模型、差分测试、并发管线与可复现性能测量。
