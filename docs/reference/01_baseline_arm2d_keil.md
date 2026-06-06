# 01_baseline ARM-2D Keil 移植参考

## 适用范围

`projects/01_baseline/` 已移植 ARM-2D 基本 DEMO，用于在 D601-F103 的 240x320 RGB565 LCD 上显示基础图形和文字叠加。本文只记录当前工程和硬件相关的稳定入口、配置和验收标准；Keil CLI 的通用用法以 `C:\Users\liang\.agents\skills\keil\SKILL.md` 为准。

当用户明确要求不用 hwpod 时，本流程直接维护 Keil 工程和本地文件，不经过 device-pod 命令。

## 固定入口

- 工作区根目录：`F:\Work\D601-HWLAB`。
- Keil 工程：`F:\Work\D601-HWLAB\projects\01_baseline\Projects\MDK-ARM\atk_f103.uvprojx`。
- Keil target：`USART`。
- Keil 可执行文件：`C:\Keil_v5\UV4\UV4.exe`。
- 下载探针 UID：`95FFF39D3DB47E0D`。
- 串口验收：`COM9`，`115200 8N1`。

## 工程文件布局

- LCD 驱动入口：`projects/01_baseline/User/d601_lcd.c` 和 `projects/01_baseline/User/d601_lcd.h`。
- ARM-2D DEMO 入口：`projects/01_baseline/User/d601_arm2d_demo.c` 和 `projects/01_baseline/User/d601_arm2d_demo.h`。
- ARM-2D 源码目录：`projects/01_baseline/Middlewares/Arm-2D/`。
- 工程本地移植配置：`projects/01_baseline/Middlewares/Arm-2D/Port/arm_2d_cfg.h`。
- CMSIS-DSP 最小兼容头：`projects/01_baseline/Middlewares/Arm-2D/Port/arm_math.h`。

`d601_lcd_draw_bitmap()` 是 ARM-2D partial framebuffer 写回 LCD 的固定出口，输入为 RGB565 像素缓冲，内部负责按 LCD 边界裁剪后设置窗口并逐像素写入。

## Keil 工程配置

`atk_f103.uvprojx` 需要保留以下 ARM-2D 相关 include path：

```text
..\..\Middlewares\Arm-2D\Port
..\..\Middlewares\Arm-2D\Library\Include
```

`atk_f103.uvprojx` 需要保留以下 ARM-2D 相关 source：

```text
..\..\User\d601_arm2d_demo.c
..\..\Middlewares\Arm-2D\Library\Source\arm_2d.c
..\..\Middlewares\Arm-2D\Library\Source\arm_2d_draw.c
```

ARM-2D 源码依赖 GNU 扩展语法，Keil target 需开启 `<uGnu>1</uGnu>`。维护 `.uvprojx` 时应串行修改和验证 XML，避免多个工具并发写入导致 `</Project>` 之后出现重复尾段或脏 XML。

## 资源约束与移植策略

- 当前 DEMO 使用 partial framebuffer，不使用全屏 framebuffer。
- PFB 尺寸固定为 `240 x 32 x RGB565`，RAM 占用约 `15360` 字节。
- `arm_2d_cfg.h` 关闭异步、transform、filter、log 等非必要能力，只保留基础 RGB565 fill/draw 路径。
- `arm_math.h` 只提供 ARM-2D 当前最小源码集合所需的 `q7_t`、`q15_t`、`q31_t`、`q63_t`、`float32_t` 和 `clip_q63_to_q31()` 兼容定义；若后续引入 transform/filter 等更多 ARM-2D 源文件，应重新评估是否需要完整 CMSIS-DSP。
- ARM-2D 源码只纳入 `arm_2d.c` 和 `arm_2d_draw.c`；新增特性时再按编译缺失补充 source，避免一次性引入未使用模块。

## 运行流程

`main.c` 在 LCD 初始化后调用 `d601_arm2d_demo_show()`，随后打印 LCD ID、ARM-2D 渲染完成信息和 JSON-RPC ready 提示。主循环继续处理 JSON-RPC，并由 `d601_arm2d_demo_task()` 维持 DEMO 刷新；串口主动调试时不再周期性输出 LCD tick，避免污染 JSON-RPC 响应。

`d601_arm2d_demo_show()` 的职责：

- 首次进入时调用 `arm_2d_init()`。
- 按 32 行 stripe 绑定 ARM-2D tile 到本地 PFB。
- 使用 `arm_2d_rgb16_fill_colour()` 绘制背景、色块、面板和柱状装饰。
- 通过 `d601_lcd_draw_bitmap()` 将每个 stripe 写回 LCD。
- 最后用 `d601_lcd_show_string()` 叠加 `ARM-2D`、`RGB565 PFB`、`D601 F103`、`BASIC DEMO` 等文字。

## 编译、下载与串口验收

直接 Keil 编译：

```powershell
py -3 C:\Users\liang\.agents\skills\keil\keil-cli.py build --wait -p F:\Work\D601-HWLAB\projects\01_baseline\Projects\MDK-ARM\atk_f103.uvprojx -t USART
```

直接 Keil 下载并运行：

```powershell
py -3 C:\Users\liang\.agents\skills\keil\keil-cli.py program --wait -p F:\Work\D601-HWLAB\projects\01_baseline\Projects\MDK-ARM\atk_f103.uvprojx -m daplink --program-backend keil -u 95FFF39D3DB47E0D -t USART
```

串口抓取：

```powershell
Push-Location C:\Users\liang\.agents\skills\serial-monitor
npm run cli -- monitor start -p COM9 -b 115200
npm run cli -- fetch --session-only --no-dedup -l 80
npm run cli -- monitor stop
Pop-Location
```

验收标准：

- Keil build 结果为 `0 Error(s), 0 Warning(s)`。
- 输出文件存在：`projects/01_baseline/Output/atk_f103.hex` 和 `projects/01_baseline/Output/atk_f103.axf`。
- 下载日志包含 `Erase Done`、`Programming Done`、`Verify OK`、`Application running ...`。
- 串口启动输出包含 `[D601-F103] LCD ID=0x7789`、`[D601-F103] ARM-2D demo rendered` 和 `[D601-F103] JSON-RPC ready on USART1 115200 8N1`。
- LCD 屏幕显示 ARM-2D 基础 DEMO，而不是旧的单色蓝底文字页。

## 已知边界

- `pyOCD reset-run` 路径可能因为目标名 `stm32f103ze` 识别问题失败；本工程 ARM-2D DEMO 的稳定下载和运行路径以 Keil UV4 download-and-run 为准。
- 若需要继续扩展 ARM-2D transform、mask、blend、font 或 PFB helper，先确认 RAM/Flash 余量，再逐项增加 ARM-2D source 和配置宏。
- 维护 ARM-2D 目录时避免保留嵌套 `.git`；当前工程应把 `Middlewares/Arm-2D` 作为项目源码目录管理。