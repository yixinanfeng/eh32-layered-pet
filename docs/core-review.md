# EH32 Core · Step 0–2.5 实现与交叉评审

这版为 Hermes 串口控制增加一个可选的 FreeRTOS 任务。Core 读取串口、解析命令并维护心跳，原 app_main 独占渲染器和 LCD。Core 初始化返回失败时，Display 继续播放本地待机动画。

## 构建与复测

在 ESP-IDF v5.4.5 环境下从仓库根目录运行。主机测试需要 C 编译器、Make 和 Python 3。

```sh
make test
make test-core-platform
python3 integrations/hermes/test_pet.py
```

`EH32_CORE` 默认关闭，依赖 `EH32_HERMES`。串口帧和桥接工具见 [Hermes 接入说明](../integrations/hermes/README.md)。原 1 MiB 应用分区容纳不下已测的 Core 镜像。以下脚本使用可选 16 MiB 表，在新目录中分别构建测速、旧 Hermes、Core＋Hermes，并离线检查产物。重复运行时选用新的输出目录。

```sh
sh tools/core/build-matrix.sh build-step25-matrix
python3 tools/core/verify-layout.py partitions/eh32_16m.csv build-step25-matrix/bench build-step25-matrix/hermes build-step25-matrix/core
```

**旧设备迁移注意事项。** 新表把 otadata 放在 0x10000，正好覆盖旧 factory 镜像起点。使用在用设备前需核对原分区、备份 NVS 和应用、验证恢复路径。先用空白测试板验证空 otadata 下从 0x20000 启动。两个 4 MiB 应用槽和 7 MiB 私有资产区为容量预留，资产仍随应用链接，OTA 下载和回滚留待后续验证。 [分区表](../partitions/eh32_16m.csv) · [可选配置](../config/step25-16m.defaults)

## 双方评审中影响实现的决定

| 讨论点 | 评审发现与采用方案 |
|---|---|
| 任务数量 | 初稿建议独立监控任务。实现先加一个 4 KiB 栈的 Core 任务，待量出采样耗时与帧延迟后再决定是否拆分。 |
| 显示内存 | 初稿按 8 行估算，复审核对到原实现为 20 行。沿用 240 × 20 × 2 字节 × 2 块，共 19,200 B。8 行方案单独对比提交次数和整帧耗时，避免把条带优化计入 Core 收益。 |
| 动画所有权 | Core 每约 20 ms 最多读 64 B，Display 按目标 15 FPS 取快照。只有实际取用的目标能成为下一次转场起点。重复帧只刷新心跳，合法 !24 表示在线待机，10 秒没有合法帧进入离线待机。 |
| 事件拥塞 | 32 × 24 B 普通队列现用于诊断探测，队满零等待返回 ESP_ERR_TIMEOUT。先入队再通知，Core 用同一个通知等待点。表情走最新值快照。独立 STOP 回执、故障锁存和 Display 主动唤醒仍属后续设计。 |
| 启动失败 | Step 0–2 复审发现 Core 启动失败会退出显示循环。Step 2.5 在串口、队列或任务创建返回错误时采用本地待机，撤销未发布的队列，按需恢复串口标志，单独记录恢复错误。适用前提是 Display 已初始化。 |

源码入口为 [Core](../main/core.c)、[Hermes 状态与转场](../main/hermes.h) 和 [显示循环](../main/demo.c)。[原始基线 dd970d4](https://github.com/yixinanfeng/eh32-layered-pet/tree/dd970d41a2d96daf05808c770ff91648ef6cf566)

## 已复测与待验证

- 主机回归覆盖 702 组转场、23,166 帧局刷比对，另有 20,000 帧在相同输入批次和合成时刻下与原解析器逐字节对比 RGB565。桥接测试通过 11 项。 [差分测试](../host/core_hermes.c)
- 六种启动失败注入和一组正常对照各运行 432 帧。失败组进入循环呼吸，未创建 Core 任务，探测和快照计数均为零。主机使用模拟时钟和无屏板级实现。 [故障注入](../host/step02_mock/test_fallback.c)
- 交付时 IDF 5.4.5 同表构建记录中，Core 镜像 1,049,776 B，较 Step 0–2 增加 336 B。相对旧 Hermes，静态 DRAM 增量 5,376 B。主机复审复现了分区表往返及对齐、重叠、容量三个拒绝用例。实际构建尺寸随工具链和版本信息变化。
- 待板测项目包括冷启动、真实 UART 掉线与恢复、实屏 15 FPS、DMA 时序、分核 CPU、堆与栈余量、100 次断连恢复和 24 小时长稳。当前仓库的 [board.c](../main/board.c) 默认使用无屏实现。
