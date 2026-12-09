[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string[]]$ExePaths
)

$ErrorActionPreference = 'Stop'

# Real Win32 startup regression test: --ui-smoke creates the main window
# and every child control through WM_CREATE before destroying it. A
# CreateWindowA/WM_CREATE failure returns a nonzero process exit code.
# No game files are opened and no interactive dialog should appear.
foreach ($exe in $ExePaths) {
    if (-not (Test-Path -LiteralPath $exe -PathType Leaf)) {
        throw "GUI startup test executable not found: $exe"
    }

    $fullPath = (Resolve-Path -LiteralPath $exe).ProviderPath
    $process = $null

    try {
        $process = Start-Process -FilePath $fullPath -ArgumentList '--ui-smoke' -PassThru

        if (-not $process.WaitForExit(15000)) {
            $process.Kill()
            $process.WaitForExit()
            throw "GUI startup smoke test timed out: $fullPath"
        }

        if ($process.ExitCode -ne 0) {
            throw "GUI startup smoke test failed: $fullPath (exit $($process.ExitCode))"
        }

        Write-Host "PASS: main window and child controls initialized: $fullPath"
    }
    finally {
        if ($null -ne $process) {
            $process.Dispose()
        }
    }
}
