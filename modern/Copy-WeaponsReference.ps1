[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$OutputDirectory
)

$ErrorActionPreference = 'Stop'

# Git uses LF; the original Windows 9x/NT Notepad expects CRLF.
# Keep the GitHub reference unchanged and normalize only packaged copies.
$sourcePath = Join-Path $PSScriptRoot 'WEAPONS.md'
$targetPath = Join-Path $OutputDirectory 'WEAPONS.md'
$content = [System.IO.File]::ReadAllText($sourcePath, [System.Text.Encoding]::UTF8)

if ($content.Length -eq 0 -or $content -match '[^\x00-\x7F]') {
    throw 'WEAPONS.md must be nonempty 7-bit ASCII for legacy Windows.'
}

$normalized = $content.Replace("`r`n", "`n").Replace("`r", "`n")
[System.IO.File]::WriteAllText(
    $targetPath,
    $normalized.Replace("`n", "`r`n"),
    [System.Text.Encoding]::ASCII
)

# Self-check that line endings are CRLF, without changing source files.
$bytes = [System.IO.File]::ReadAllBytes($targetPath)
for ($i = 0; $i -lt $bytes.Length; ++$i) {
    if ($bytes[$i] -eq 10 -and ($i -eq 0 -or $bytes[$i - 1] -ne 13)) {
        throw 'WEAPONS.md packaging produced an LF-only newline.'
    }
}

Write-Host "Packaged legacy-readable WEAPONS.md: $targetPath"
