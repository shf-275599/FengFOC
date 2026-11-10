[CmdletBinding()]
param(
    [ValidateRange(0, 256)]
    [int]$Jobs = 8
)

$ErrorActionPreference = 'Stop'

# 只构建不烧录：调用根 Makefile，产物在 build\BaseProject.elf/.hex/.bin。
# 依赖：make 在 PATH 中。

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
Write-Host "Built: $(Join-Path $PSScriptRoot 'build\BaseProject.elf')"
