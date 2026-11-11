# AGENTS.md

面向 OpenCode 会话的本仓库关键约定。与 H743 参考工程（`STM32H743IIT6_V/Multi-Protocol-Motion-Control-Master/BaseProject`）同构，细节差异以本文为准。

## 工程形态：STM32G474RET6 裸机 + Makefile

- CubeMX 配置源 `BaseProject.ioc`（LQFP64 / Makefile 工具链 / FW G4 V1.6.3）。**裸机**：无 FreeRTOS、无 RTOS 线程，`main()` 大循环 + `HAL_Delay`。时钟 HSE 8MHz → PLL(M2/N85/P2) = SYSCLK 170MHz，APB1/APB2 = HCLK = 170MHz。使能外设仅 USART3 + TIM1。
- 代码分层（新文件均须登记根 `Makefile`）：`Core/` CubeMX 生成外设 init；`APP/TIM/app_timer.c` 应用层定时器回调；`FOC/` Clark/Park 数学变换；`Common/` mylog 日志；`BSP/` 目前为空目录（预留，未登记 Makefile、git 不跟踪）。
- TIM1 更新中断已使能（PSC=0、ARR=1699 → 170MHz/1700 = **100kHz**），`HAL_TIM_PeriodElapsedCallback` 实现在 `APP/TIM/app_timer.c`，当前做 FOC 原型验证：模拟三相电流 → Clark/Park → `printf` 直出 d、q、alpha、beta、Ia、Ib、Ic 七列 CSV 波形。
- 构建环境是 Windows：会话运行在 WSL（路径 `/mnt/f/...`）时，构建、烧录、读串口一律经 `powershell.exe` 执行，PowerShell 内用 `F:\...` 盘符路径，工作区内文件操作用相对路径。工具链（`arm-none-eabi-gcc`、`make`、`openocd`、`STM32_Programmer_CLI`）路径见 `windows-embedded-dev-loop` skill 的 `tool-paths.ini`。
- 无测试、无 CI。验证方式 = 构建 + 烧录 + 串口日志。

## 常用命令（仓库根目录，Windows PowerShell）

- 一键构建 + 烧录：`.\make-flash.ps1 [-Jobs N]`（仅 DAP-Link：构建 → OpenOCD 烧写 → 校验 → 自动复位运行）
- 只构建：`.\make.ps1 [-Jobs N]`；清理：`.\clean.ps1`；直接 `make` 亦可（产物 `build/BaseProject.elf/.hex/.bin`）
- 在线调试：`.vscode/launch.json`（cortex-debug + OpenOCD，DAP-Link；端口由 cortex-debug 自行分配，勿注入自定义端口，见"高频陷阱"）

## 烧录通道：仅 DAP-Link（OpenOCD SWD）

- **DAP-Link**：`-f interface/cmsis-dap.cfg -f target/stm32g4x.cfg -c "gdb_port disabled" -c "program <hex> verify reset exit"`，成功判据 `** Verified OK **` 与 `** Resetting Target **`。两个坑照搬 H7 实测：① 必须加 `gdb_port disabled`——本机 3333 端口落在 Hyper-V/WinNAT 保留段，GDB server bind 必败且报 `No error`；② `-c` 参数按 TCL 解析，路径反斜杠须先换正斜杠。脚本已内置这两点。本工程未配置 USB DFU 回退（H7 工程有，勿照搬）。

## 串口与日志（本项目唯一验证通道）

- **USART3**（PB10=TX, PB11=RX，115200-8-N-1，TTL 模块共地）。**不是** H7 工程的 USART1/PA9/PA10——从 H7 工程过来时勿照搬串口号与引脚。USB 转 TTL 本次枚举为 **COM27**（COM 号会漂移，以 .NET `GetPortNames()` 枚举为准；COM18 是 H7 板的 CH340，COM9 是另一台乱码设备，勿混淆）。
- **printf 链路**：`printf` → `syscalls.c` 的 `_write` → `__io_putchar`（实现在 `Core/Src/usart.c` USER CODE 0，TC 轮询 + 写 TDR）。参考博客（cnblogs.com/hai-feng-dev/p/18774946）的单串口方案是 AC5/AC6 的 `fputc` 写法，**GCC/newlib 下不适用**，对应落点就是 `__io_putchar`（CubeMX 已内置该链路）。
- **日志**统一用 `Common/mylog`（`LOG_ERROR/WARN/INFO/DEBUG` 四级彩色，编译期 `LOG_LEVEL` 缺省 INFO）。中断上下文禁止调用 mylog（内部用 printf/vprintf，非重入）——当前 `app_timer.c` 的 TIM1 中断回调因此用裸 `printf` 输出。注意 printf 链路是 TC 轮询阻塞式且非重入，100kHz 中断高频输出与主循环 mylog 并发时存在行交错风险，改动输出链路时须评估。
- 运行期现象：复位后先出 `[I][APP] G474 BaseProject boot OK, SYSCLK=170MHz`（main.c USER CODE 2），随后每秒一条 `[I][SYSTEM] running, tick=N`（main 大循环），叠加 TIM1 中断输出的 CSV 波形流；日志行首的 ANSI 颜色转义属正常输出。

## CubeMX

- 涉及 CubeMX 管辖配置（引脚、时钟、外设）的修改必须按顺序：改 `.ioc` → CubeMX 代码生成 → 再改 USER CODE 区。CLI 静默生成命令见 H7 工程 AGENTS.md（`D:\STM32CubeMX\STM32CubeMX` 下 `java -jar STM32CubeMX.exe -q <脚本>`）。
- **重新生成会重建 Makefile 并丢弃手工修改，生成后必须回补** `C_SOURCES` 与 `C_INCLUDES`（当前各 3 条）：`APP/TIM/app_timer.c`、`FOC/foc.c`、`Common/Src/mylog.c`；`-IAPP/TIM`、`-IFOC`、`-ICommon/Inc`。（本工程比 H7 少一项坑：`STM32G474xx_FLASH.ld` 无手工修改，不用回补。）另：重生成会翻转生成文件行尾（实测 `startup_stm32g474xx.s` LF→CRLF），git diff 显示全文件重写属正常，内容未必有变。
- `Core/` 下生成文件只改 `/* USER CODE BEGIN x */ ... /* USER CODE END x */` 区内，重生成会保留。

## 高频陷阱

1. `.ps1` 脚本必须 UTF-8 with BOM：无 BOM 时 PowerShell 5.1 按 ANSI 误读中文报语法错误（H7 实测，两工程同一台机器）。
2. 串口日志捕获启动行：先保持 COM 口打开，再经 OpenOCD 触发复位（`-c "init; reset run; shutdown"`），tick 从 1 重计即复位成功。
3. 串口无输出时先确认：板子是否在跑（tick 心跳）、接线（模块 RXD→PB10、共地）、COM 口是否枚举变化。
4. **调试（cortex-debug + OpenOCD）端口归属**（2026-11-10 实测结论）：gdb server 端口由 cortex-debug 自行分配与管理（默认组 5000/50001/50002，实测本机可用），launch.json **不得注入 `openOCDLaunchCommands` 自定义端口**——注入后 OpenOCD 实际监听端口与 cortex-debug 预期端口错位，gdb 报 `could not connect (error 138)`（曾误判为需要 3344/`tcl_port disabled` 规避，实测推翻：原生形态一次通过）。烧录场景不同：`make-flash.ps1` 的 `gdb_port disabled` 是必需的（烧录不需要 gdb server，且默认端口在本机保留段内 bind 必败）。排障速查：① TCP 不可达 → OpenOCD 未存活，查 stderr（server 端口 bind 失败整进程退出且报 `No error`）；② 连接报 error 138 → 端口/地址错位；③ CMSIS-DAP `Examination failed`/transfer mismatch → 探针瞬时状态，清残留 openocd 进程重试自愈，仍失败重插探针 USB；④ 命令行模拟调试会话时 `continue` 不返回 → 目标已越过断点，先 `monitor reset halt` 再 continue（VS Code 内 runToEntryPoint 自动处理，无需手动）。

## 代码修改约定

- 新增源文件/头文件目录须同步加入根 `Makefile` 的 `C_SOURCES`/`C_INCLUDES`（手动维护，CubeMX 重生成后先回补既有条目（清单见 CubeMX 节）再加新条目）。
- 提交信息：Conventional Commits + 中文描述，如 `feat(usart): ...`、`fix(build): ...`；禁止 AI 签名。分支 `main`。
