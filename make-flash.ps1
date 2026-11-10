[CmdletBinding()]
param(
    [ValidateRange(0, 256)]
    [int]$Jobs = 8
)

$ErrorActionPreference = 'Stop'

# 一键构建并烧录（仅 DAP-Link / CMSIS-DAP 通道，OpenOCD SWD）：
#   构建根 Makefile -> 烧写 build\BaseProject.hex 到 0x08000000 -> 校验 -> 自动复位运行。
# 依赖：make 在 PATH 中；openocd 在 PATH 中或环境变量 OPENOCD 指定 openocd.exe 全路径。
# 实测坑（勿删）：
#   1) -c "gdb_port disabled"：本机 3333 端口落在 Hyper-V/WinNAT 端口排除范围，
#      OpenOCD 启动 GDB server 必然 bind 失败且报 No error；烧录场景不需要 GDB server。
#   2) -c 参数按 TCL 解析，Windows 反斜杠路径会被当转义符（如 \b 变退格符），
#      传入前须把路径反斜杠换成正斜杠。

# 构建（PS5.1 下 EAP=Stop + 2>&1 会把 native stderr 当异常抛出，构建期间临时放宽）
$make = Get-Command make -ErrorAction SilentlyContinue
if (-not $make) { throw 'make was not found. Install GNU Make (arm-none-eabi toolchain) or add it to PATH.' }

$makeArgs = @('-C', $PSScriptRoot)
if ($Jobs -gt 0) { $makeArgs += "-j$Jobs" }
Write-Host 'Building BaseProject...'
$prevEap = $ErrorActionPreference
$ErrorActionPreference = 'Continue'
& make @makeArgs 2>&1 | ForEach-Object { Write-Host $_ }
$ErrorActionPreference = $prevEap
if ($LASTEXITCODE -ne 0) { throw "Build failed (exit $LASTEXITCODE)" }

$hexPath = Join-Path $PSScriptRoot 'build\BaseProject.hex'
if (-not (Test-Path -LiteralPath $hexPath -PathType Leaf)) { throw "Missing HEX after build: $hexPath" }
Write-Host "Built: $hexPath"

# 烧写 -> 校验 -> 自动复位运行
$command = Get-Command openocd -ErrorAction SilentlyContinue
$candidates = @($env:OPENOCD)
if ($command) { $candidates += $command.Source }
$openocdExe = $candidates | Where-Object { $_ -and (Test-Path -LiteralPath $_ -PathType Leaf) } | Select-Object -First 1
if (-not $openocdExe) { throw 'openocd was not found. Add it to PATH or set OPENOCD to the openocd.exe full path.' }

# 路径反斜杠换正斜杠后再传给 -c（TCL 转义）
$hexForTcl = $hexPath -replace '\\', '/'
Write-Host "Flashing via DAP-Link (OpenOCD SWD): $hexPath"
& $openocdExe -f interface/cmsis-dap.cfg -f target/stm32g4x.cfg -c "gdb_port disabled" -c "program $hexForTcl verify reset exit"
if ($LASTEXITCODE -ne 0) { throw "OpenOCD flash failed: $LASTEXITCODE" }
Write-Host @'
FLASH DONE: BaseProject @ 0x08000000 (verified) via DAP-Link.
已自动复位运行新固件，串口无输出时按 RST 或重新上电。
'@
