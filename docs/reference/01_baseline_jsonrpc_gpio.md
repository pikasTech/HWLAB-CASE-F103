# 01_baseline 串口 JSON-RPC GPIO 参考

## 适用范围

`projects/01_baseline/` 在 USART1 上提供 JSON-RPC v1.0 主动调试入口，用于通过 `board-comm` 对 D601-F103 的一组受控 GPIO 进行读取、写入和翻转。本文只记录当前工程、硬件和 `board-comm` 的稳定连接方式、API 语义、分层边界和验收标准；`board-comm` 的通用 CLI 规范以 `C:\Users\liang\.agents\skills\board-comm\SKILL.md` 为准。

该入口面向主动请求/响应式调试；如果只是观察启动日志，仍可使用 `serial-monitor`，但不要与 `board-comm jrpcserial` 同时抢占同一个 COM 口。

## 固定入口

- Keil 工程：`F:\Work\D601-HWLAB\projects\01_baseline\Projects\MDK-ARM\atk_f103.uvprojx`。
- Keil target：`USART`。
- 串口承载：`COM9`，`115200 8N1`，请求和响应均为 UTF-8 文本。
- 协议形态：JSON-RPC 1.0，请求不包含 `jsonrpc` 版本字段。
- 请求方法：`GET`、`PUT`。
- 路径位置：`params[0]` 固定为 API 路径字符串，后续 `params[1..]` 为该路径的位置参数。
- 响应形态：成功为 `{"result":...,"error":null,"id":...}`，失败为 `{"result":null,"error":{"code":...,"message":"..."},"id":...}`。

## 板端分层

板端按通信链路、JSON-RPC 核心协议和硬件驱动分层，避免把 USART、协议解析和 GPIO 读写混在同一个文件中。

- 通信链路层：`projects/01_baseline/User/d601_comm_serial.c` 和 `projects/01_baseline/User/d601_comm_serial.h`，负责从 USART1 收取一行请求并发送一行响应。
- JSON-RPC 核心协议层：`projects/01_baseline/User/d601_jsonrpc_core.c` 和 `projects/01_baseline/User/d601_jsonrpc_core.h`，负责解析 `method`、`params`、`id`，统一生成成功和错误响应。
- 板级 API 路由层：`projects/01_baseline/User/d601_board_api.c` 和 `projects/01_baseline/User/d601_board_api.h`，负责把 `GET/PUT + path` 映射到具体板级能力。
- GPIO 硬件驱动层：`projects/01_baseline/User/d601_gpio.c` 和 `projects/01_baseline/User/d601_gpio.h`，负责受控 GPIO 表、初始化、读写和翻转。
- 兼容入口：`projects/01_baseline/User/jsonrpc_handler.c` 只保留 `jsonrpc_process()`，负责串接链路层与协议层。

后续增加 USB-CDC、ENET 或其他总线时，应新增独立链路层并复用 `d601_jsonrpc_core`、`d601_board_api` 和 `d601_gpio`；不要把新总线逻辑写入 GPIO driver。

## Keil 工程配置

`atk_f103.uvprojx` 的 `User` group 需要保留以下源码：

```text
..\..\User\jsonrpc_handler.c
..\..\User\d601_comm_serial.c
..\..\User\d601_jsonrpc_core.c
..\..\User\d601_board_api.c
..\..\User\d601_gpio.c
```

启动文件 `projects/01_baseline/Drivers/CMSIS/Device/ST/STM32F1xx/Source/Templates/arm/startup_stm32f103xe.s` 的 `Stack_Size` 应保持为 `0x00001000`，避免 JSON-RPC 解析、响应构造和 ARM-2D 运行态叠加时栈空间过小。

## GPIO 划分

当前对外暴露的 GPIO 表固定由 `d601_gpio.c` 维护：

| pin | alias | mode | desc | writable |
|---|---|---|---|---|
| `PB5` | `led0` | `out` | `LED0_RED` | `true` |
| `PE5` | `led1` | `out` | `LED1_GREEN` | `true` |
| `PB0` | `lcd_bl` | `out` | `LCD_BACKLIGHT` | `true` |
| `PB1` | `gpio1` | `out` | `SPARE_GPIO` | `true` |

新增 GPIO 时应先确认该引脚未被 LCD FSMC、USART1、调试口或板载外设占用，再加入 `d601_gpio.c` 的受控表；对外 API 不应允许任意字符串直接访问 MCU 所有 GPIO。

## API 语义

发现 API：

```json
{"method":"GET","params":["api"],"id":1}
```

读取系统状态：

```json
{"method":"GET","params":["system/status"],"id":1}
```

读取 GPIO 总状态：

```json
{"method":"GET","params":["hardware/gpio","status"],"id":1}
```

读取单个 GPIO：

```json
{"method":"GET","params":["hardware/gpio","read","PB5"],"id":1}
```

写 GPIO：

```json
{"method":"PUT","params":["hardware/gpio","write","PB5",1],"id":1}
```

翻转 GPIO：

```json
{"method":"PUT","params":["hardware/gpio","toggle","PB1"],"id":1}
```

GPIO 写入值支持 `0/1`、`true/false`、`set/reset`、`high/low`、`on/off`。未知 pin 应返回 `-32602`，未知路径应返回 `-32601`。

## board-comm 串口调用

`board-comm` 已增加 `jrpcserial`，用于在串口承载上复用与 `jrpctcp` 相同的 JSON-RPC v1.0 请求结构。通用 CLI 语义以 `C:\Users\liang\.agents\skills\board-comm\SKILL.md` 为准，本工程固定参数如下：

```powershell
Push-Location C:\Users\liang\.agents\skills\board-comm
py -3 board-comm-cli.py jrpcserial --serial-port COM9 --baudrate 115200 --timeout 8 get api
py -3 board-comm-cli.py jrpcserial --serial-port COM9 --baudrate 115200 --timeout 8 get system/status
py -3 board-comm-cli.py jrpcserial --serial-port COM9 --baudrate 115200 --timeout 8 get hardware/gpio status
py -3 board-comm-cli.py jrpcserial --serial-port COM9 --baudrate 115200 --timeout 8 put hardware/gpio write PB5 1
py -3 board-comm-cli.py jrpcserial --serial-port COM9 --baudrate 115200 --timeout 8 get hardware/gpio read PB5
Pop-Location
```

`board-comm` 的 `config.json` 可把 `default_serial_target` 设为 `COM9 / 115200 / jsonrpc`，这样本工程可简写为：

```powershell
py -3 board-comm-cli.py jrpcserial --timeout 8 get hardware/gpio status
```

## 串口占用边界

`COM9` 是当前 JSON-RPC 主动请求入口。`board-comm jrpcserial` 与 `serial-monitor` 不能同时读取 `COM9`：

- 做主动 JSON-RPC 调用前，先停止 `serial-monitor`。
- 做启动日志抓取时，不要同时执行 `board-comm jrpcserial`。
- 板端不应在主循环周期性打印 tick 到同一个串口，否则会增加 JSON-RPC 响应与日志混行的概率。
- 当前 `main.c` 只保留启动阶段提示和 JSON-RPC ready 提示，主循环不再周期性输出 `LCD OK tick`。

停止串口监听：

```powershell
Push-Location C:\Users\liang\.agents\skills\serial-monitor
npm run cli -- monitor stop
Pop-Location
```

## 编译下载与验收

编译：

```powershell
py -3 C:\Users\liang\.agents\skills\keil\keil-cli.py build --wait -p F:\Work\D601-HWLAB\projects\01_baseline\Projects\MDK-ARM\atk_f103.uvprojx -t USART
```

下载并运行：

```powershell
py -3 C:\Users\liang\.agents\skills\keil\keil-cli.py program --wait -p F:\Work\D601-HWLAB\projects\01_baseline\Projects\MDK-ARM\atk_f103.uvprojx -m daplink --program-backend keil -u 95FFF39D3DB47E0D -t USART
```

验收标准：

- Keil build 为 `0 Error(s), 0 Warning(s)`。
- Keil 下载日志包含 `Erase Done`、`Programming Done`、`Verify OK`、`Application running ...`。
- `board-comm check` 返回 `0 errors, 0 warnings`。
- `GET api` 返回 `project=D601-F103`、`jsonrpc=1.0` 和 GPIO 路由清单。
- `GET hardware/gpio status` 返回 4 个受控 GPIO，并包含 `PB5`、`PE5`、`PB0`、`PB1`。
- `PUT hardware/gpio write PB5 1` 后，`GET hardware/gpio read PB5` 返回 `value=1`。
- `PUT hardware/gpio write PB5 0` 后，`GET hardware/gpio read PB5` 返回 `value=0`。
- `GET hardware/gpio read BADPIN` 返回 JSON-RPC 错误 `code=-32602`。

## 扩展约束

- JSON-RPC 路由统一保持 `GET/PUT + params[0] path` 风格，不新增 `gpio.write` 这类方法名即业务名的并行口径。
- 通信链路层只做收发帧，不解析 GPIO 业务参数。
- JSON-RPC 核心层只解析协议字段和构造响应，不直接访问 HAL GPIO。
- GPIO driver 只暴露受控表中的 pin，不开放任意端口和引脚号直接写入。
- 若增加 USB-CDC 或 ENET，优先新增 `d601_comm_usb_cdc.*` 或 `d601_comm_enet.*`，让 `jsonrpc_process()` 或新的调度入口选择链路层，不复制一套 JSON-RPC parser。