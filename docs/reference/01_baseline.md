# 01_baseline 基线工程

## 适用范围

`projects/01_baseline/` 是 STM32F103 基础串口基线工程，用于验证 Keil 编译、LUele CMSIS-DAP 下载，以及 USART1 启动信息抓取。工程基于厂商 HAL 标准例程 `docs/reference/厂商资料/4，程序源码/2，标准例程-HAL库版本/实验5 串口实验/` 裁剪而来。

## 硬件与接口

- 目标芯片：STM32F103ZE，Keil target 名称为 `USART`。
- DAP：LUele.CMSIS-DAP，Keil/keil-cli 使用 `probe_uid=205536951525`；原始 pyOCD 命令使用 `host_unique_id=SN.33FF4D5074`。
- IDCODE：`0x1BA01477`。
- 串口：USART1，`PA9=TX`、`PA10=RX`，接到主机 `COM8`，波特率 `115200 8N1`。
- 工程已将 `projects/01_baseline/Projects/MDK-ARM/atk_f103.uvoptx` 绑定到 `LUele.CMSIS-DAP (205536951525)`，避免多 DAP 在线时误选 probe。

## 编译与下载

所有 Keil CLI 命令在 `C:/Users/lyon/.agents/skills/keil` 下执行。通用 CLI 语义以 `C:/Users/lyon/.agents/skills/keil/SKILL.md` 为准，本节只记录本工程固定参数。

```powershell
py -3 keil-cli.py build -p 'D:\Work\HWLAB-workspace\projects\01_baseline\Projects\MDK-ARM\atk_f103.uvprojx' -t USART
py -3 keil-cli.py program --wait -p 'D:\Work\HWLAB-workspace\projects\01_baseline\Projects\MDK-ARM\atk_f103.uvprojx' -m daplink --program-backend keil -u 205536951525 -t USART
```

判定标准：

- build 返回 `success=true`，`warning_count=0`。
- program 返回 `success=true`，Keil 下载日志包含 `Erase Done`、`Programming Done`、`Verify OK`、`Application running ...`。
- 输出文件位于 `projects/01_baseline/Output/atk_f103.hex` 和 `projects/01_baseline/Output/atk_f103.axf`。

## 串口抓取

所有 serial-monitor 命令在 `C:/Users/lyon/.agents/skills/serial-monitor` 下执行。通用 CLI 语义以 `C:/Users/lyon/.agents/skills/serial-monitor/SKILL.md` 为准，本节只记录本工程固定参数。

```powershell
npm run cli -- monitor start -p COM8 -b 115200
npm run cli -- fetch --session-only --no-dedup -l 100
npm run cli -- fetch --out 'D:\Work\HWLAB-workspace\projects\01_baseline\captures\serial_boot_capture.txt' --all --format text --session-only --no-dedup
npm run cli -- monitor stop
```

启动信息判定标准：串口抓取中至少包含以下文本。

```text
[01_baseline] STM32F103 USART1 baseline ready
[01_baseline] baud=115200 pins=PA9(TX)/PA10(RX)
[01_baseline] project=projects/01_baseline target=USART
[01_baseline] dap=205536951525 idcode=0x1BA01477
[01_baseline] tick=0
```

参考抓取文件：`projects/01_baseline/captures/serial_boot_capture.txt` 和 `projects/01_baseline/captures/serial_boot_capture.jsonl`。

## 启动模式诊断与正常启动要求

STM32F103 正常从用户 Flash 启动的硬件条件是 `BOOT0=0`；当 `BOOT0=1` 且 `BOOT1=0` 时会进入系统存储器 Bootloader。ST 官方参考见 [RM0008](https://www.st.com/resource/en/reference_manual/rm0008-stm32f101xx-stm32f102xx-stm32f103xx-stm32f105xx-and-stm32f107xx-advanced-armbased-32bit-mcus-stmicroelectronics.pdf) 和 [AN2606](https://www.st.com/resource/en/application_note/an2606-introduction-to-system-memory-boot-mode-on-stm32-mcus-stmicroelectronics.pdf)。

本板当前实测现象：硬件 reset 后 `0x00000000` 映射到 `0x1FFFF000` 系统存储器，USART Bootloader 同步字节 `0x7F` 返回 `0x79` ACK。这说明目标在 reset 采样阶段实际进入了系统 Bootloader；Flash 本身有效，`0x08000000` 处向量表可读。

诊断命令：

```powershell
& 'D:\Work\HWLAB-workspace\projects\01_baseline\tools\check_boot_mode.ps1'
```

正常 Flash 启动的判定标准：

- `0x00000000` 读出的前两个 word 应与 `0x08000000` 的初始 MSP 和 Reset_Handler 一致。
- `reg pc sp` 在 reset halt 后应显示 `pc=0x0800....`、`sp=0x2000....`。
- USART Bootloader 同步测试不应返回 `0x79` ACK。

若仍返回 `0x79`，优先排查硬件 BOOT0：

- 厂商硬件手册图 2.1.7.1 显示，BOOT0 通过 R10=10K 接到 BOOT 排针，BOOT1/PB2 通过 R11=10K 接到 BOOT 排针；因此 B0 跳线帽接 GND 只是 10K 下拉，不是把 MCU BOOT0 硬短到 GND。
- 确认 BOOT 跳线帽在排针左列 `3-5` 位置，而不是接到 VCC 的 `1-3` 位置；B1 可接右列 `4-6` 到 GND。
- 用万用表或示波器直接量 MCU BOOT0 线在 NRST 释放瞬间是否为低电平；只看跳线帽位置不能排除外部电路覆盖。
- 若接了板载 USB-UART、一键下载电路或带 DTR/RTS 的调试器串口，确认这些控制线没有以更强驱动把 BOOT0 拉高；必要时断开自动下载控制线，或只接 TX/RX/GND 的独立串口。
- 若 BOOT0 下拉较弱或跳线接触不可靠，可临时加强 BOOT0 到 GND 的下拉作为验证。

当前验收接受约束：在硬件 BOOT0 覆盖源未定位或未改板前，本工程接受使用下面脚本从 Flash 向量表启动，作为稳定调试和串口抓取路径：

```powershell
& 'D:\Work\HWLAB-workspace\projects\01_baseline\tools\launch_flash_from_vectors.ps1'
```

脚本会从 `0x08000000` 读取初始 MSP 和 Reset_Handler，设置 `VTOR=0x08000000`，写入 `sp`、`pc`、`xpsr`、`primask`、`faultmask`、`basepri` 后 `go`。如果只想在已 halt 的目标上重入应用并避免复位阶段串口杂波，可加 `-SkipHardwareReset`。

## 维护边界

- `projects/01_baseline/User/main.c` 保留为最小 USART1 启动打印，不再依赖 LCD、按键、LED 或复杂板级外设。
- 周期 tick 使用简单 busy-wait 节流，避免在手动向量跳转路径下依赖 HAL tick 时基。
- 若后续确认硬件复位始终能从 Flash 正常启动，可保留 `launch_flash_from_vectors.ps1` 作为调试备用入口，但验收仍以串口启动信息为准。