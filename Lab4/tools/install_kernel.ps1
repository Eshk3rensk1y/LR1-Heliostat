#requires -Version 5.1
# Official vendor copy. No nested .git is put into user's Git repository.
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$target = Join-Path $root 'firmware/Middlewares/FreeRTOS-Kernel'
$version = 'V11.3.3'
$source = 'https://github.com/FreeRTOS/FreeRTOS-Kernel.git'
if (Test-Path (Join-Path $target 'include/FreeRTOS.h')) {
    Write-Host 'Pinned FreeRTOS source is already installed.'
    exit 0
}
$temporary = Join-Path $env:TEMP ('heliostat-freertos-' + [guid]::NewGuid().ToString('N'))
try {
    Write-Host "Cloning official FreeRTOS $version into a temporary folder..."
    & git clone --depth 1 --branch $version $source $temporary
    if ($LASTEXITCODE -ne 0) { throw 'FreeRTOS download failed. Check internet and Git.' }
    $revision = (& git -C $temporary rev-parse HEAD).Trim()
    $needed = @('include', 'tasks.c', 'list.c', 'queue.c', 'portable/GCC/ARM_CM0', 'portable/MemMang/heap_4.c', 'LICENSE.md')
    foreach ($item in $needed) {
        if (!(Test-Path (Join-Path $temporary $item))) { throw "Missing official FreeRTOS file: $item" }
    }
    New-Item -ItemType Directory -Force $target | Out-Null
    foreach ($item in $needed) {
        $dest = Join-Path $target $item
        New-Item -ItemType Directory -Force (Split-Path $dest -Parent) | Out-Null
        Copy-Item -LiteralPath (Join-Path $temporary $item) -Destination $dest -Recurse -Force
    }
    ("FreeRTOS-Kernel $version`nCommit $revision`n" + $source) | Set-Content (Join-Path $target 'KERNEL_VERSION.txt') -Encoding Ascii
    Write-Host "FreeRTOS $version copied without nested Git metadata. Commit $revision"
} finally {
    if (Test-Path $temporary) { Remove-Item $temporary -Recurse -Force }
}
