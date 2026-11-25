# FengFOC Python 示波器设计（JustFloat 自动标名）

- 日期：2026-11-25
- 状态：已确认（brainstorming 产出）
- 范围：固件侧通道名下发与命令接收 + PC 端 Python 示波器

## 1. 背景与目标

VOFA+ 的 JustFloat 通道按位置命名（ch0..chN），改名只能在 UI 逐个手点，且
VOFA+ 1.3.10 完全不持久化通道改名（已实测：配置目录/注册表/布局文件均无名字落盘）。
固件通道表每次调整，上位机就要手动重改一大批名字。

目标：做一个 Python 示波器，通道名与分组由固件在连接时下发，**固件通道表怎么改，
上位机零手改**；同时提供命令发送能力（调参不切软件）。VOFA+ 兼容性不受影响。

## 2. 总体架构与数据流

```
STM32G474 固件                          PC 端 Python 示波器
┌──────────────────────┐               ┌──────────────────────┐
│ Print_Tx_Loop (1kHz)  │ JustFloat 2M  │ 读取线程: 尾同步帧解析   │
│ JustFloat 帧 (DMA TX) │ ────────────→ │ → 环形缓冲(50k点/通道)  │
│                       │               │ pyqtgraph 30fps 增量刷新│
│ 命令解析 (RX DMA)      │   NAME?\n     │ 分组多子图 + 游标       │
│ 主循环执行命令          │ ←──────────── │ 命令栏(SP=10? 等)      │
│                       │ CH00:…\n×38   │                       │
│                       │ END\n         │                       │
└──────────────────────┘               └──────────────────────┘
```

连接流程：示波器连接串口 → 发送 `NAME?\n` → 固件暂停 JustFloat 数据流 →
以文本行回传全部通道名 → `END\n` → 恢复数据流 → 进入正常波形显示。
VOFA+ 不会发送 `NAME?`，因此永远看不到名字帧，完全向后兼容。

## 3. 握手与命令协议

- 传输层：USART3，2000000 波特率，8N1（现有配置不变）。
- 名字行格式：`CH<index>:<名称>[|<分组>]\n`，例：`CH01:目标机械角度|pos\n`。
  分组标记可选；无标记的通道在上位机归入"其他"组。名称与分组由固件单一事实源定义。
- 握手：上位机发 `NAME?\n`；固件暂停数据流后逐行发送 38 行名字，以 `END\n` 结束并恢复。
  名字数据约 1.2KB@2Mbps ≈ 6ms，暂停窗口预留 200ms 足够。
- 命令集（第一版，格式沿用参考工程 `XX=xx?` 风格，命令以 `\n` 结尾）：
  - `NAME?` — 名字握手
  - `START?` / `STOP?` — 启动/停止电机（Func_MotorStart / Func_MotorStop）
  - `SP=<f>?` — 目标机械角速度（Func_Set_Target_MSpeed）
  - `POS=<f>?` — 目标机械角度（Func_Set_Target_MAngle）
  - `IQ=<f>?` — 目标 Q 轴电流（Func_Set_Target_Iq）
  - 每条命令回执 `OK\n`；仅命令发出者会收到回执，VOFA+ 不发命令则无感知。
- 降级：上位机 NAME? 握手 500ms 超时（旧固件）→ 通道名退化为 `ch0..chN`、
  全部进"其他"组，其余功能不受影响。

## 4. 固件侧改动

| 文件 | 改动 |
| --- | --- |
| `FengFOC/UserData_Communicate.h` | 新增 `const char *const channel_names[CH_COUNT]`，与 `User_Usart_Tx` 的 fdata 赋值同文件相邻放置，逐通道对应；`_Static_assert` 保证数组长度与 CH_COUNT 一致 |
| `FengFOC/UserData_Function.h` | `User_Peripheral_Init()` 增加 `HAL_UARTEx_ReceiveToIdle_DMA(&huart3, rxbuf, N)` 并关闭半传输中断（RX DMA 已配置 Circular，直接可用） |
| `APP/Callback/app_callback.c` | 新增 `HAL_UARTEx_RxEventCallback`：接收一行命令存入缓冲、置就绪标志、自动重启 RX DMA；不在中断上下文做耗时操作 |
| 命令执行 | 主循环（`FengFOC_Main_Loop` 附近）处理就绪命令：`NAME?` → 置 print_suppress → Print_Tx_Loop 跳过发送 → 阻塞发送名字行与 `END\n` → 清标志；参数命令调用 Feng 对应 Func_Set 接口并回执 `OK\n` |

实现要点：

- 名字响应在主循环执行，与 Print_Tx_Loop 天然互斥，无需额外锁。
- RX DMA 重启失败由下一轮主循环重试（参考工程同款模式）。
- 命令行缓冲写满无换行即清空重来。

## 5. 上位机示波器

- 位置：工程内 `tools/oscilloscope/`，文件拆分 `parser.py`（JustFloat 尾同步解析 + NAME 握手）、`gui.py`（界面）、`main.py`（入口/串口管理），单文件 ≤ ~400 行。
- 技术栈：Python 3 + pyqtgraph + pyserial；读取线程独立，GUI 线程 QTimer 30fps 增量刷新。
- 布局：工具栏（串口选择/连接、暂停、清屏、游标开关）+ 分组多子图区（按 `|group` 分组：pos/vel/curQ/curD/其他，各组独立坐标轴，可拖分隔）+ 右侧通道栏（名字+色块+显隐+实时值，按组折叠）+ 底部命令输入栏（历史下拉）与状态栏（COM/帧率/丢帧数）。
- 游标：双竖游标（pyqtgraph LinearRegionItem），锁定后显示 Δt 与各可见通道 ΔV。
- 缓冲：每通道环形缓冲 50k 点（对齐 VOFA+ 使用习惯）。
- 串口异常：状态栏报警，指数退避自动重连，重连后重新 NAME? 握手。

## 6. 错误处理

| 场景 | 处理 |
| --- | --- |
| 字节流错位/垃圾字节 | 尾 `00 00 80 7F` 扫描自动重同步，丢帧计数显示在状态栏 |
| 固件 RX DMA 重启失败 | 主循环下一轮重试 |
| 命令行超长无换行 | 缓冲清空重来 |
| 名字数组与 CH_COUNT 不符 | `_Static_assert` 编译期拦截 |
| NAME? 握手超时 | 上位机降级为 ch0..chN 命名，功能不受影响 |
| 串口断开 | 自动重连 + 重握手 |

## 7. 验证标准

1. 固件：串口助手发 `NAME?` 收到 38 行名字 + `END` 且数据流恢复；发 `SP=10?`
   电机目标速度实变、回执 `OK\n`。
2. 示波器：连接即自动显示带名字、按组分布的波形；双游标可读 Δt/ΔV；
   命令栏发 `SP=10?` 后速度通道跟踪变化。
3. 回归：VOFA+ 直连行为不变（不发 `NAME?` 即无任何额外字节）。

## 8. 实施依赖

- Windows 侧 Python 3 + `pip install pyqtgraph pyserial`（安装前须用户确认）。
- 固件构建/烧录沿用 `make.ps1` / `make-flash.ps1`（Windows PowerShell 工具链）。
- 验证闭环沿用 windows-embedded-dev-loop（构建烧录 → 现象确认 → 串口判定）。
