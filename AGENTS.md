# D601-F103 Device Pod Workspace

- 根目录是 `F:\Work\D601-HWLAB`；本 workspace 只操作 `D601-F103`，不要切到其他 device-pod。
- 默认 device-pod 入口：开始任务、恢复中断或上下文压缩后执行 `hwpod bootsharp --pod-id D601-F103`；若用户明确要求不用 hwpod，则以对应直连工具流程为准。
- 当前 APP 工程是 `projects/01_baseline/Projects/MDK-ARM/atk_f103.uvprojx`，Keil target 为 `USART`，Keil 路径为 `C:\Keil_v5\UV4\UV4.exe`。
- 常用 hwpod 入口：`hwpod D601-F103:workspace:/projects/01_baseline build start` 编译，`hwpod D601-F103:debug-probe download start --capture-uart uart/1 --capture-duration-ms 8000 --approved --reason "download and COM9 validation"` 下载并抓串口。
- Keil 直连入口：用户要求不用 hwpod 时，`01_baseline` 的 ARM-2D 基本 DEMO 工程配置、编译、下载和串口验收见 `docs/reference/01_baseline_arm2d_keil.md`。
- 串口 JSON-RPC GPIO 入口：`01_baseline` 通过 `COM9 115200 8N1` 支持 JSON-RPC v1.0 读写 GPIO，板端分层、API、`board-comm jrpcserial` 用法和验收标准见 `docs/reference/01_baseline_jsonrpc_gpio.md`。
- LCD/ARM-2D 入口在 `projects/01_baseline/User/d601_lcd.c`、`projects/01_baseline/User/d601_lcd.h`、`projects/01_baseline/User/d601_arm2d_demo.c` 和 `projects/01_baseline/User/d601_arm2d_demo.h`；工程细节见 `docs/reference/01_baseline.md` 和 `docs/reference/01_baseline_arm2d_keil.md`。
- 修改文本源码时优先使用补丁式小改；新增 C 源文件后需同步加入 Keil 工程，避免只改源码未改 `atk_f103.uvprojx`。