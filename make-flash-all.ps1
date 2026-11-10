[CmdletBinding()]
param(
    [ValidateRange(0, 256)]
    [int]$Jobs = 8
)

$ErrorActionPreference = 'Stop'

# 一键构建并烧录（两条通道并列，自动探测，DAP-Link 优先，不可用时回退 USB DFU）：
#   构建根 Makefile -> 烧写 build\BaseProject.hex 到 0x08000000 -> 校验。
#   1) DAP-Link / CMSIS-DAP 探针（OpenOCD + SWD）：探针在线且目标应答时优先使用，
#      烧写 -> 校验 -> 自动复位运行，无需手动操作。
#   2) USB DFU（STM32CubeProgrammer + 芯片内置系统 bootloader）：回退通道。
#      前提：芯片须已进入系统 bootloader（按住板上 BOOT 键约 1 秒后松开），
#      USB 线为数据线且直连芯片 USB 引脚。
# 注意：DFU 模式下不支持硬件复位（-rst 会报错），烧录完成后需手动按 RST 运行固件。

function Resolve-ProgrammerCli {
    $command = Get-Command STM32_Programmer_CLI.exe -ErrorAction SilentlyContinue
    $candidates = @($env:STM32_PROGRAMMER_CLI)
    if ($command) { $candidates += $command.Source }
    $candidates += @('D:\STM32CubeProgrammer\bin\STM32_Programmer_CLI.exe', 'C:\Program Files\STMicroelectronics\STM32Cube\STM32CubeProgrammer\bin\STM32_Programmer_CLI.exe', 'C:\Program Files\STMicroelectronics\STM32CubeProgrammer\bin\STM32_Programmer_CLI.exe')
    $cli = $candidates | Where-Object { $_ -and (Test-Path -LiteralPath $_ -PathType Leaf) } | Select-Object -First 1
    if (-not $cli) { throw 'STM32_Programmer_CLI.exe was not found. Set STM32_PROGRAMMER_CLI, add it to PATH, or install STM32CubeProgrammer.' }
    return $cli
}

function Invoke-Programmer {
    param([string]$Cli, [string[]]$Arguments)
    & $Cli @Arguments | Out-Host
    if ($LASTEXITCODE -ne 0) { throw "STM32CubeProgrammer failed: $LASTEXITCODE" }
}

function Resolve-OpenOcd {
    # DAP-Link 通道为可选通道：找不到 OpenOCD 时返回 $null，由调用方回退 DFU
    $command = Get-Command openocd -ErrorAction SilentlyContinue
    $candidates = @($env:OPENOCD)
    if ($command) { $candidates += $command.Source }
    return $candidates | Where-Object { $_ -and (Test-Path -LiteralPath $_ -PathType Leaf) } | Select-Object -First 1
}

function Test-DapLink {
    param([string]$OpenOcdExe)
    # SWD 真实连接探测：探针不在线 / 四线未接好 / 目标无应答均返回非 0
    # OpenOCD 输出走 stderr，PS5.1 下 EAP=Stop + 重定向会把 stderr 当异常抛出，探测期间放宽并静默
    $prevEap = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    & $OpenOcdExe -f interface/cmsis-dap.cfg -f target/stm32g4x.cfg -c "gdb_port disabled" -c 'init; targets; shutdown' *> $null
    $code = $LASTEXITCODE
    $ErrorActionPreference = $prevEap
    return ($code -eq 0)
}

$make = Get-Command make -ErrorAction SilentlyContinue
if (-not $make) { throw 'make was not found. Install GNU Make (arm-none-eabi toolchain) or add it to PATH.' }

$projectRoot = $PSScriptRoot
$hexPath = Join-Path $projectRoot 'build\BaseProject.hex'

# 构建（在工程根目录执行根 Makefile；PS5.1 下 EAP=Stop + 2>&1 会把 native stderr 当异常抛出，构建期间临时放宽）
$makeArgs = @('-C', $projectRoot)
if ($Jobs -gt 0) { $makeArgs += "-j$Jobs" }
Write-Host 'Building BaseProject...'
$prevEap = $ErrorActionPreference
$ErrorActionPreference = 'Continue'
& make @makeArgs 2>&1 | ForEach-Object { Write-Host $_ }
$ErrorActionPreference = $prevEap
if ($LASTEXITCODE -ne 0) { throw "Build failed (exit $LASTEXITCODE)" }
if (-not (Test-Path -LiteralPath $hexPath -PathType Leaf)) { throw "Missing HEX after build: $hexPath" }
Write-Host "Built: $hexPath"

# 烧录通道自动探测：DAP-Link（OpenOCD+SWD）优先，不可用时回退 USB DFU，两通道并列
$openocd = Resolve-OpenOcd
$dapReady = $false
if ($openocd) {
    Write-Host 'Probing DAP-Link (CMSIS-DAP) via OpenOCD...'
    $dapReady = Test-DapLink $openocd
}

if ($dapReady) {
    # 烧写 hex（自带地址 0x08000000）-> 校验 -> 自动复位运行
    # 注意：-c 参数按 TCL 解析，反斜杠会被当转义符（\b 会被吃成退格符），须先换成正斜杠
    $hexForTcl = $hexPath -replace '\\', '/'
    Write-Host "Flashing via DAP-Link (OpenOCD SWD): $hexPath"
    # gdb_port disabled：烧录不需要 GDB server，且 3333 可能被占用/落进 Hyper-V 端口保留段导致 bind 失败
    & $openocd -f interface/cmsis-dap.cfg -f target/stm32g4x.cfg -c "gdb_port disabled" -c "program $hexForTcl verify reset exit"
    if ($LASTEXITCODE -ne 0) { throw "OpenOCD flash failed: $LASTEXITCODE" }
    Write-Host @'
FLASH DONE: BaseProject @ 0x08000000 (verified) via DAP-Link.
已自动复位运行新固件，串口无输出时按 RST 或重新上电。
'@
} else {
    if ($openocd) {
        Write-Host 'DAP-Link not reachable (probe absent or target no ack), falling back to USB DFU.'
    } else {
        Write-Host 'OpenOCD not found, falling back to USB DFU.'
    }

    $cli = Resolve-ProgrammerCli

    # 枚举确认芯片已进入 DFU 模式，未进则给出操作提示
    Write-Host 'Checking DFU device...'
    $listOutput = (& $cli -l 2>&1 | Out-String)
    if ($listOutput -match 'No STM32 device in DFU mode') {
        throw @'
No STM32 device in DFU mode connected.
请让芯片进入系统 bootloader：按住板上 BOOT 键约 1 秒（期间板载 LED 亮）后松开，
然后重新运行本脚本。烧录完成后按 RST 运行固件。
'@
    }

    # 烧写 hex（自带地址 0x08000000）并校验；DFU 模式不支持 -rst，需手动复位
    Invoke-Programmer $cli @('-c', 'port=USB1', '-d', $hexPath, '-v')

    Write-Host @'
FLASH DONE: BaseProject @ 0x08000000 (verified).
DFU 模式无法软件复位，请按板上 RST 键（或重新上电）运行新固件。
'@
}
