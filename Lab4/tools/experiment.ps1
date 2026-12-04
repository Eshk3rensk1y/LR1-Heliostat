#requires -Version 5.1
param([ValidateSet('normal','mode3000','queue-flood','heap-fail','tick100','baseline')][string]$Kind='normal')
$ErrorActionPreference='Stop'
$root=(Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
Push-Location $root
try {
    if (!(Test-Path 'firmware/Middlewares/FreeRTOS-Kernel/include/FreeRTOS.h')) { throw 'Run install_kernel.ps1 first.' }
    $extra = switch($Kind) {
        'mode3000' {'-DLAB4_S3_BLOCK_MS=3000'}
        'queue-flood' {'-DLAB4_QUEUE_FLOOD=1'}
        'heap-fail' {'-DLAB4_HEAP_BYTES=2048'}
        'tick100' {'-DLAB4_TICK_RATE_HZ=100'}
        'baseline' {'-DLAB4_S3_ENABLE=0'}
        default {''}
    }
    if (Test-Path 'build/lab4') { Remove-Item 'build/lab4' -Recurse -Force }
    Write-Host "Building scenario: $Kind. Extra CFLAGS: $extra"
    & docker run --rm -v "${PWD}:/workspace" -w /workspace stm32-build make -f Lab4/Makefile all "EXTRA_CFLAGS=$extra"
    if ($LASTEXITCODE -ne 0) { throw 'Compile failed; send complete console output.' }
    Write-Host 'Firmware ready. Restart Wokwi; it reads the new build/lab4/*.elf.'
} finally { Pop-Location }
