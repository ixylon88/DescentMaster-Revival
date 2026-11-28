[CmdletBinding()]
param(
    [switch]$SkipTests
)

$ErrorActionPreference = 'Stop'

# Run this script from a 32-bit (x86) Visual Studio Developer Command Prompt.
if (-not (Get-Command cl.exe -ErrorAction SilentlyContinue)) {
    throw 'cl.exe not found. Open an x86 Visual Studio Developer Command Prompt.'
}

$root = $PSScriptRoot
$output = Join-Path $root 'out'
New-Item -ItemType Directory -Force -Path $output | Out-Null

Push-Location $output
try {
    $core = Join-Path $root 'core\dms_probe.c'
    $tests = Join-Path $root 'tests\test_probe.c'
    $gui = Join-Path $root 'win32\main.c'

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $core $tests /Fe:dms-probe-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'C89 core test build failed.' }

    if (-not $SkipTests) {
        & .\dms-probe-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'C89 core tests failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $core $gui /Fe:DmsEditor32.exe /link /SUBSYSTEM:WINDOWS,4.0 user32.lib kernel32.lib comdlg32.lib
    if ($LASTEXITCODE -ne 0) { throw 'Win32 application build failed.' }

    Write-Host 'Built modern/out/DmsEditor32.exe (read-only prototype).'
    Write-Host 'No additional runtime DLLs are intentionally linked; inspect imports before retro-OS compatibility claims.'
}
finally {
    Pop-Location
}
