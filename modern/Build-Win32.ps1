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
    $format = Join-Path $root 'core\dms_format.c'
    $fields = Join-Path $root 'core\dms_fields.c'
    $fieldsTests = Join-Path $root 'tests\test_fields.c'
    $formatTests = Join-Path $root 'tests\test_formats.c'
    $tests = Join-Path $root 'tests\test_probe.c'
    $gui = Join-Path $root 'win32\main.c'
    $resource = Join-Path $root 'win32\app.rc'
    $resourceDir = Join-Path $root 'win32'

    if (-not (Get-Command rc.exe -ErrorAction SilentlyContinue)) {
        throw 'rc.exe not found. Start a Visual Studio Developer Command Prompt.'
    }
    if (-not (Get-Command mt.exe -ErrorAction SilentlyContinue)) {
        throw 'mt.exe not found. Install the Windows SDK manifest tools.'
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $core $format $tests /Fe:dms-probe-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'C89 core test build failed.' }

    if (-not $SkipTests) {
        & .\dms-probe-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'C89 core tests failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $core $format $formatTests /Fe:dms-format-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'C89 format test build failed.' }

    if (-not $SkipTests) {
        & .\dms-format-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'C89 format tests failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $core $format $fields $fieldsTests /Fe:dms-fields-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'C89 fields test build failed.' }

    if (-not $SkipTests) {
        & .\dms-fields-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'C89 fields tests failed.' }
    }

    # Resource ID 1, type 24 is the conventional embedded executable manifest.
    & rc.exe /nologo "/I$resourceDir" /fo app.res $resource
    if ($LASTEXITCODE -ne 0) { throw 'Win32 manifest resource compilation failed.' }

    # Compile C sources separately: /TC must not treat the binary .res as C.
    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS /c $core $format $fields $gui
    if ($LASTEXITCODE -ne 0) { throw 'Win32 source compilation failed.' }

    # Link the resource directly; disable the auto-manifest to avoid duplicate ID 1.
    & link.exe /nologo /OUT:DmsEditor32.exe /SUBSYSTEM:WINDOWS,4.0 /MANIFEST:NO dms_probe.obj dms_format.obj dms_fields.obj main.obj app.res user32.lib kernel32.lib gdi32.lib comdlg32.lib
    if ($LASTEXITCODE -ne 0) { throw 'Win32 application link failed.' }

    # Verify the *built EXE*, not just the source XML.
    $manifestArgument = '/inputresource:' + (Join-Path $output 'DmsEditor32.exe') + ';#1'
    & mt.exe -nologo $manifestArgument '-out:embedded-manifest.xml'
    if ($LASTEXITCODE -ne 0) { throw 'Built EXE has no readable embedded manifest.' }

    $embeddedManifest = Get-Content -LiteralPath 'embedded-manifest.xml' -Raw
    if ($embeddedManifest -notmatch '<dpiAware(?:\s[^>]*)?>\s*true\s*</dpiAware>') {
        throw 'The embedded EXE manifest is missing dpiAware=true.'
    }

    Write-Host 'Built modern/out/DmsEditor32.exe (read-only, system-DPI aware).'
    Write-Host 'Verified embedded DPI manifest (RT_MANIFEST, ID 1).'
    Write-Host 'No additional runtime DLLs are intentionally linked; inspect imports before retro-OS compatibility claims.'
}
finally {
    Pop-Location
}
