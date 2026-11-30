# 设计文档：VOFA+ 滑块运行时动态调 PID

- 日期：2026-11-30
- 工程：BaseProject（STM32G474RET6，CubeMX + Makefile，FengFOC）
- 状态：设计已确认

## 1. 背景与现状

目标：在 VOFA+ 上位机中拖动滑块控件，运行时动态调整 FengFOC 各控制环 PID 参数，同时 JustFloat 波形流持续输出，实现"边看波形边调参"。

探索确认的现状：

- JustFloat 波形流已开启（`Enable_USART_TX_JustFloat=1`，38 通道，含各环
  target/real/output/integral，专为调参观测设计，见 `FengFOC/UserData_Communicate.h`）。
- Shell 命令系统完整（`FengFOC/Feng_Shell.c`，`"命令名 数值"` 行协议，
  STREAM 波形流 / TERMINAL 终端双模式互斥）。
- 12 条 PID 调参命令已在终端路径实现（`FengFOC/UserData_Shell.h`，
  设置后自动 `PID_Init` 重算离散系数并清积分）。
- **缺口**：STREAM 波形流模式下 `Shell_ProcessStreamChar` 只识别整行
  `shell`（切终端用），其他整行输入全部丢弃——滑块发来的调参命令无效。
  终端模式能调 PID 但 JustFloat 波形停发，无法观察响应曲线。
- **已知缺陷**（不在本次修复范围，但影响路径设计）：`Feng_transceive.c`
  的 `Receive_Event` 用 `HAL_UART_Transmit_DMA(..., sizeof(rx_data))` 回发
  整个 128 字节缓冲区（含旧数据），会污染 JustFloat 流并可能与其他发送
  DMA 冲突。

## 2. 方案选择

选定 **方案 C：独立旁路解析器**（FengFOC 库文件零改动）。

- 备选 A（扩展 STREAM 行解析，改 `Feng_Shell.c`）：被否——需修改库文件。
- 备选 B（改用 FireWater 文本协议）：被否——38 通道文本帧超出 2M 波特率
  预算，需降帧率且全部重写发送链路。
- C 的附带红利：滑块命令命中旁路时不调用 `Receive_Event`，上述 128 字节
  回显缺陷不会被触发，无需动库代码即可实现静默执行。

## 3. 架构与数据流

```
USART3 DMA 空闲中断 (APP/Callback/app_callback.c HAL_UARTEx_RxEventCallback)
  ├─ Shell 处于终端模式? ──是──> 原路径 Receive_Event()（终端行编辑，零改动）
  └─ 波形流模式（上电默认，滑块调参全程所处模式，波形持续发送）:
       ├─ 帧内容匹配 PID 命令名? ──是──> 旁路: 拷贝到滑块缓冲 + 置请求标志
       │                                    （不调 Receive_Event → 无回显、不进 Shell）
       └─ 不匹配（如 "shell"） ────> 原路径 Receive_Event()（切终端功能保留）

主循环 (Core/Src/main.c USER CODE 区)
  └─ Slider_Loop(): 请求标志置位 → strtof 解析数值 → 赋值 PID 参数
       → PID_Init() 重算离散系数（静默：不回显、不打印，
         JustFloat 波形持续输出不中断）
```

分工原则：

- **中断上下文只做**：12 个命令名的短前缀 `memcmp` 匹配 + 帧拷贝（微秒级，
  不推迟 TIM2 10kHz 中断；不做 strtof、不做 PID_Init）。
- **主循环做**：数值解析与参数执行，与现有 Shell 命令执行同上下文。
- **帧假设**：每帧一条命令。USART3 2M 波特率下一条命令行（约 11 字节）
  约 55 µs 内发完，DMA 空闲事件天然按行分隔；VOFA+ 滑块一次发送一行。
  收到的帧按"整帧一行"处理（`buffer[0..Size-1]` 为一条命令，
  结尾的 `\r`/`\n` 容忍）。

## 4. 旁路命令集（12 条，命名与终端命令严格一致）

| 命令 | 作用 | 操作对象 |
|---|---|---|
| `CurDKp <值>` / `CurDKi` / `CurDKd` | 电流 D 轴环 | `Feng.transfer.Current_D` |
| `CurQKp <值>` / `CurQKi` / `CurQKd` | 电流 Q 轴环 | `Feng.transfer.Current_Q` |
| `VelKp <值>` / `VelKi` / `VelKd` | 速度环 | `Feng.transfer.Velocity` |
| `PosKp <值>` / `PosKi` / `PosKd` | 位置环 | `Feng.transfer.Position` |

- 命令名与 `UserData_Shell.h` 终端命令保持一致，两入口语义统一：
  终端模式手敲同名命令仍走原 Shell 路径。
- APP 层实现独立（约 3 行/条：赋值 + `PID_Init`，不依赖 `UserData_Shell.h`
  的 static inline 函数）。
- 命令名匹配区分大小写（与 Shell 一致）；数值格式 `strtof` 可解析即可
  （支持 `2.5`、`0.05`、`-1` 等）。

## 5. 行为说明

- **静默执行**：波形流下命令无回显、无打印反馈，JustFloat 流零污染；
  调参效果直接从波形通道观察。
- **默认工作流（滑块调参的日常用法）**：波形流模式是上电默认状态，
  滑块调参**全程在此模式进行**——拖滑块即调参，38 通道 JustFloat 波形
  （含 fdata[29..31] 三相占空比 Da/Db/Dc、各环 target/real/output/
  integral）持续输出不中断，**无需任何模式切换、无需 shell 参与**。
- **与 shell 的关系（shell 为独立功能）**：shell 与滑块调参互不依赖。
  旁路仅在波形流模式（`Shell.mode == SHELL_MODE_STREAM`）生效，目的只是
  终端模式下不抢 shell 的行编辑输入（保护原有功能）。用户发 `shell`
  进终端是独立的调试用法（此时波形停发为 FengFOC 库既定行为），终端内
  手敲同名 PID 命令同样可调参；`exit` 回波形流后滑块继续生效。
- **PID_Init 清积分**：每次设置后该环积分/微分历史清零（换参数旧积分
  作废，库设计的预期行为）。拖动滑块过程中电机存在积分重积的过渡，
  属预期现象。
- **数值合法性**：解析失败（非数字）时丢弃该帧，不执行、不打印。

## 6. 文件改动清单

| 文件 | 改动 | 说明 |
|---|---|---|
| `APP/Slider/app_slider.c` | 新建 | 旁路命令表、匹配函数、`Slider_Loop` |
| `APP/Slider/app_slider.h` | 新建 | 对外接口：匹配/循环函数声明 |
| `APP/Callback/app_callback.c` | 修改 | USART3 回调加分流判断（约 10 行） |
| `Core/Src/main.c` | 修改 | 主循环 USER CODE 区加一行 `Slider_Loop()` |
| `Makefile` | 修改 | `C_SOURCES` 加 `APP/Slider/app_slider.c` |
| `docs/VOFA+滑块调参配置.md` | 新建 | VOFA+ 滑块控件绑定命令模板的配置说明 + 12 命令一览 |
| `FengFOC/` 库文件 | **零改动** | — |

## 7. 验证

- **编译**：`make.ps1`（Windows PowerShell，按工程既定流程；不在 WSL 构建）。
- **功能**（用户侧 VOFA+ 实测，全程波形流模式）：
  1. 波形流模式下拖 `VelKp` 滑块，速度环阶跃响应曲线随之变化，三相
     占空比等 38 通道波形持续刷新无中断、无文本毛刺；
  2. `shell` 切终端 → `help` 列出 PID 命令 → 手敲 `VelKp 2.5` 有反馈
     （终端路径回归不受影响）→ `exit` 回波形流后滑块继续生效；
  3. `Motor`/`Speed` 等非 PID 命令在波形流下行为不变（仍被忽略，只有
     旁路命令集生效）。

## 8. 交付决策记录

- 波形流下调参命令**静默执行**（用户确认）。
- 交付包含 **VOFA+ 上位机配置说明文档**（用户确认）。
- 实现方案选 **C 独立旁路解析器**（用户确认，FengFOC 库零改动）。
