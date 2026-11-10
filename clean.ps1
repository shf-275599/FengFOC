[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'

# 清理构建目录（build/ 由 Makefile 的 BUILD_DIR 生成）
$buildDirectory = Join-Path $PSScriptRoot 'build'

if (Test-Path -LiteralPath $buildDirectory) {
    # 防御：只删除工程目录内的 build 文件夹
    $projectRoot = [IO.Path]::GetFullPath($PSScriptRoot).TrimEnd([IO.Path]::DirectorySeparatorChar)
    $resolved = [IO.Path]::GetFullPath($buildDirectory).TrimEnd([IO.Path]::DirectorySeparatorChar)
    if (-not $resolved.StartsWith("$projectRoot$([IO.Path]::DirectorySeparatorChar)", [StringComparison]::OrdinalIgnoreCase)) {
        throw "Refusing to delete outside project: $resolved"
    }
    Write-Host "Cleaning build directory..."
    Remove-Item -LiteralPath $buildDirectory -Recurse -Force
}
else {
    Write-Host 'Build directory does not exist.'
}

Write-Host 'Build cleanup completed.'
