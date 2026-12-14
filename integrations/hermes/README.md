# 用 Hermes Agent 驱动 EH32

插件在运行 Hermes 的电脑上监听[官方插件事件](https://hermes-agent.nousresearch.com/docs/developer-guide/plugins/)，把状态名发给同机的桥接程序。网页和串口可以同时使用。网页用仓库里的 WebAssembly 引擎渲染，不需要构建前端。

## 先看动作

在仓库根目录用 Python 3.10 或更高版本运行以下命令。网页模式只需要 Python 标准库。

```sh
python3 integrations/hermes/bridge.py --demo
```

打开 [本机桌宠](http://127.0.0.1:18320/)。标有「模拟演示」时会循环展示状态，不会调用模型。按 Ctrl+C 停止演示。

## 接到自己的 Hermes

在运行 Hermes 的同一台电脑上，从仓库根目录安装。下列命令适用于 macOS 和 Linux。使用其他 profile 时请指定该 profile 的 HERMES_HOME，并在相同 profile 启用。

```sh
dest="${HERMES_HOME:-$HOME/.hermes}/plugins/eh32_pet"
mkdir -p "$dest"
cp integrations/hermes/eh32_pet/*.py integrations/hermes/eh32_pet/plugin.yaml "$dest/"
hermes plugins enable eh32_pet
python3 integrations/hermes/bridge.py
```

重启已有的 Hermes CLI 或 Gateway，打开 [本机桌宠](http://127.0.0.1:18320/)，在 Hermes 中发一条消息。「本地桥接已连接」只表示网页已连到桥接程序。看到「正在思考」和最近活动时间更新，才说明收到了事件。无反应时可用 `hermes plugins list` 检查插件和当前 profile。旧版本如果缺少某个 hook，对应动作不会触发。停用可执行 `hermes plugins disable eh32_pet` 后重启 Hermes。

| 触发事件 | 桌宠表现 |
| --- | --- |
| pre_transcription | 开始转写语音时播放聆听，最长 30 秒 |
| pre_llm_call | 新一轮对话开始，唤醒并思考 |
| on_tool_start / post_tool_call | 搜索时低头看书，右上角的省略号依次跳动，读写代码时思考，其他工具使用平常姿势。网页显示具体状态 |
| pre_approval_request / post_approval_response | 侧头等确认，结束后恢复正在执行的动作 |
| clarify 工具 | 歪头看向问号，等用户补充信息，最长 10 分钟 |
| post_llm_call / on_session_end | 正常回复按语气选择表情，中断时无语，失败时噘嘴 |
| 空闲 60 秒 | 东张西望、打哈欠、打盹、睡着 |

搜索后，插件会检查本轮回复。明确说「查到了」「答案是」时亮灯泡约 4 秒，说「没找到」或提出疑问时显示问号约 5 秒。只结束搜索工具不会触发灯泡。这些规则判断的是回复语气，不能核实答案真伪。

## 情绪自主决策

已有旧版插件的用户也需要重新复制上面的文件并重启 Hermes，新版新增了 `emotion.py`。桥接和插件请同时更新。

默认情况下，插件只在本机分析本轮回复和用户消息，使用中文短语、部分英文和表情符号，不增加模型调用。先看回复里直接表达的感受，再用用户的夸奖或分享食物等线索区分简短的回应。没有明确语气时保持平常。规则会过滤常见引用、代码和否定表达，复杂反话、转述、长文本仍可能误判。每条消息最多分析前 8192 个字符。

| 用户 | Hermes | 动作 |
| --- | --- | --- |
| 你真可爱 | 谢谢你 | 害羞 |
| 给你一碗米饭 | 谢谢你 | 馋嘴 |
| 一直记得你的生日 | 我好感动，谢谢你 | 感动 |
| 要不要关灯 | 我不害怕 | 平常 |

在仓库根目录执行 `python3 integrations/hermes/try_chat.py` 可以逐轮输入模拟对话。终端打印判断结果，如果另一个终端运行着不带 `--demo` 的桥接，网页和已连接的串口也会播放相应动作。试验时建议暂停真实会话，以免覆盖它的显示。

### 可选的模型选择

启动 Hermes 前设置 `export EH32_MODEL_EXPRESSION=1`，或在 Gateway 服务环境中设置同名变量并重启。启用后，模型可以通过 `eh32_expression` 工具为本轮回复选择 19 种表情之一，或指定疑惑（`question`）和找到答案（`found`）。工具参数形如 `{"mood":"giggle"}`。可选值见 [EXPRESSIONS](eh32_pet/__init__.py)。该模式会增加工具描述的上下文用量，调用工具时还可能增加推理轮次。模型是否调用工具取决于其自身判断和 Hermes 工具集设置。取消环境变量并重启即可关闭。

中断和失败优先于模型选择。正常完成时使用本轮最后一个有效选择，未选择时使用本地规则。表情持续约 5 秒，新消息可以立即打断。普通无明显情绪的回复保持平常。完成只表明本轮对话结束，无法证明实际任务成功。

插件不读取麦克风，不向桥接程序转发语音、消息正文、工具参数、工具结果或会话 ID。尚未接入 TTS 音量。

桥接只监听 127.0.0.1，接收 UDP 18321 上的状态名，通过 HTTP 18320 的 /events 单向推送。可用 `--port` 更改网页端口。仅适合可信本机，本机其他进程也能发送状态。GitHub Pages 无法直接显示这台机器的实时状态。

单个插件实例跟随最近开始的对话。有会话 ID 的旧会话事件会忽略，缺少 ID 的审批事件和多进程共用端口时可能串台。UDP 不保留历史，桥接重启后等待下一条事件。思考和工具状态 5 分钟、审批 10 分钟没有新事件会恢复平常姿势，避免 Hermes 异常退出后动作卡住。

## 可选的 ESP32-S3 串口

1. 先按[固件接入指南](../../docs-技术说明.md)实现自己板子的屏幕初始化。默认 board.c 没有驱动实体屏。
2. 在 ESP-IDF 的 `idf.py menuconfig` 中开启 `EH32_HERMES`，使用 115200 波特的 UART 控制台，构建并烧录。默认关闭，保留原测速循环。
3. 关闭串口监视器。安装 `python3 -m pip install pyserial` 后运行 `python3 integrations/hermes/bridge.py --serial /dev/ttyUSB0`，替换为实际串口名，也可使用 COM3 等。加 `--demo` 可以先测试屏幕。
4. 桥接程序发送 ASCII 帧，例如 `!05` 加换行表示思考。00–23 对应 main/eh.h 的动作编号，24 启动自动待机，25、26、27 分别对应看书、疑惑、找到答案（动画编号 24、25、26）。请同步更新固件和桥接程序。每 3 秒重发当前状态，重复帧不会重启动画。10 秒收不到心跳，固件进入待机。

## 测试

在仓库根目录运行 `python3 integrations/hermes/test_pet.py` 检查情绪规则、模型工具、事件顺序、并行工具、审批和超时。运行 `make test` 验证固件状态解析、待机唤醒及原有渲染测试。主机测试不包含开发板实测。
