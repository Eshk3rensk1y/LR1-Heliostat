#requires -Version 5.1
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
Push-Location $root
try {
    if (!(Test-Path 'firmware/Middlewares/FreeRTOS-Kernel/include/FreeRTOS.h')) {
        & (Join-Path $PSScriptRoot 'install_kernel.ps1')
    }
    & make lab4-build
    if ($LASTEXITCODE -ne 0) { throw 'Lab4 build failed - copy the terminal output to ChatGPT.' }
    & make lab4-test
    if ($LASTEXITCODE -ne 0) { throw 'Host tests failed - copy the output to ChatGPT.' }
    & make lab4-memory
    if ($LASTEXITCODE -ne 0) { throw 'Memory analysis failed.' }
    Write-Host 'Build and host checks finished. Start Wokwi Simulator in VS Code.'
} finally { Pop-Location }
