[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'

# All identity tests use synthetic GitHub events; they must not change the
# caller's environment or require access to an actual pull request.
$names = @(
    'GITHUB_ACTIONS',
    'GITHUB_EVENT_NAME',
    'GITHUB_EVENT_PATH',
    'GITHUB_SHA',
    'GITHUB_REF_NAME'
)
$saved = @{}
foreach ($name in $names) {
    $saved[$name] = [Environment]::GetEnvironmentVariable($name, 'Process')
}

$testDir = Join-Path ([System.IO.Path]::GetTempPath()) (
    'dms-build-info-' + [System.Guid]::NewGuid().ToString('N'))
$writer = Join-Path (Split-Path $PSScriptRoot -Parent) 'Write-BuildInfo.ps1'

try {
    New-Item -Path $testDir -ItemType Directory -Force | Out-Null

    $headSha = 'aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa'
    $mergeSha = 'bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb'
    $env:GITHUB_ACTIONS = 'true'
    $env:GITHUB_EVENT_NAME = 'pull_request'
    $env:GITHUB_SHA = $mergeSha

    $eventPath = Join-Path $testDir 'event.json'
    $env:GITHUB_EVENT_PATH = $eventPath
    $json = '{"number":42,"pull_request":{"head":{"sha":"' + $headSha + '"}}}'
    [System.IO.File]::WriteAllText($eventPath, $json)

    $prOutput = Join-Path $testDir 'pr'
    & $writer -OutputDirectory $prOutput | Out-Null
    $header = Get-Content (Join-Path $prOutput 'dms_build_info.h') -Raw
    $details = Get-Content (Join-Path $prOutput 'BUILD-INFO.txt') -Raw
    if (-not $header.Contains('PR #42 | aaaaaaaa') -or
        -not $details.Contains("PR head/source commit: $headSha") -or
        -not $details.Contains("CI checkout/merge commit: $mergeSha")) {
        throw 'Pull request identity does not preserve head vs merge commit.'
    }

    $env:GITHUB_EVENT_NAME = 'push'
    $env:GITHUB_REF_NAME = 'dev'
    $pushOutput = Join-Path $testDir 'push'
    & $writer -OutputDirectory $pushOutput | Out-Null
    $pushHeader = Get-Content (Join-Path $pushOutput 'dms_build_info.h') -Raw
    if (-not $pushHeader.Contains('dev | bbbbbbbb')) {
        throw 'Push identity is not based on its checked-out commit.'
    }

    $env:GITHUB_ACTIONS = ''
    $localOutput = Join-Path $testDir 'local'
    & $writer -OutputDirectory $localOutput | Out-Null
    $localHeader = Get-Content (Join-Path $localOutput 'dms_build_info.h') -Raw
    if (-not $localHeader.Contains('local | ')) {
        throw 'Local identity must be explicitly marked as local.'
    }

    Write-Host 'PASS: PR head, CI checkout, push and local build identities'
}
finally {
    foreach ($name in $names) {
        [Environment]::SetEnvironmentVariable($name, $saved[$name], 'Process')
    }

    if (Test-Path -LiteralPath $testDir) {
        Remove-Item -LiteralPath $testDir -Recurse -Force
    }
}
