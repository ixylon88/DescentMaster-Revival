[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$OutputDirectory
)

$ErrorActionPreference = 'Stop'

function Assert-CommitSha([string]$Sha, [string]$Description) {
    if ($Sha -notmatch '^[0-9a-fA-F]{40}$') {
        throw "$Description must be a 40-character Git commit hash."
    }

    return $Sha.ToLowerInvariant()
}

$origin = 'local'
$prNumber = ''
$headSha = ''
$checkoutSha = ''
$label = ''

if ($env:GITHUB_ACTIONS -eq 'true') {
    $checkoutSha = Assert-CommitSha $env:GITHUB_SHA 'GITHUB_SHA'

    if ($env:GITHUB_EVENT_NAME -eq 'pull_request') {
        if (-not (Test-Path -LiteralPath $env:GITHUB_EVENT_PATH -PathType Leaf)) {
            throw 'GitHub pull-request event JSON is unavailable.'
        }

        $eventData = Get-Content -LiteralPath $env:GITHUB_EVENT_PATH -Raw |
            ConvertFrom-Json
        $prNumber = [string]$eventData.number
        if ($prNumber -notmatch '^[1-9][0-9]*$') {
            throw 'GitHub pull-request number is missing or invalid.'
        }

        $headSha = Assert-CommitSha $eventData.pull_request.head.sha 'PR head SHA'
        $origin = "PR #$prNumber"
        $label = "PR #$prNumber | $($headSha.Substring(0, 8))"
    }
    else {
        $headSha = $checkoutSha
        $branch = [string]$env:GITHUB_REF_NAME
        if ([string]::IsNullOrWhiteSpace($branch)) {
            $branch = 'unknown'
        }
        $branch = ($branch -replace '[^a-zA-Z0-9._/-]', '_')
        if ($branch.Length -gt 40) {
            $branch = $branch.Substring(0, 40)
        }
        $origin = "branch $branch"
        $label = "$branch | $($headSha.Substring(0, 8))"
    }
}
else {
    # Local builds are identified by the checked-out commit if Git is present.
    $git = Get-Command git -ErrorAction SilentlyContinue
    if ($null -ne $git) {
        $candidate = & git -C (Split-Path $PSScriptRoot -Parent) rev-parse HEAD 2>$null
        if ($LASTEXITCODE -eq 0 -and $candidate -match '^[0-9a-fA-F]{40}$') {
            $headSha = $candidate.ToLowerInvariant()
        }
    }

    $checkoutSha = $headSha
    if ($headSha) {
        $label = "local | $($headSha.Substring(0, 8))"
    }
    else {
        $label = 'local | unknown commit'
    }
}

New-Item -ItemType Directory -Force -Path $OutputDirectory | Out-Null

$header = @(
    '/* Generated during compilation. Do not commit or edit by hand. */'
    '#ifndef DMS_BUILD_INFO_H'
    '#define DMS_BUILD_INFO_H'
    ('#define DMS_BUILD_LABEL "' + $label + '"')
    '#endif'
) -join [Environment]::NewLine

$details = @(
    "Build label: $label"
    "Build origin: $origin"
    "PR number: $prNumber"
    "PR head/source commit: $headSha"
    "CI checkout/merge commit: $checkoutSha"
    "Note: PR builds may compile GitHub's temporary merge commit."
) -join [Environment]::NewLine

[System.IO.File]::WriteAllText(
    (Join-Path $OutputDirectory 'dms_build_info.h'),
    $header + [Environment]::NewLine, [System.Text.Encoding]::ASCII)
[System.IO.File]::WriteAllText(
    (Join-Path $OutputDirectory 'BUILD-INFO.txt'),
    $details + [Environment]::NewLine, [System.Text.Encoding]::UTF8)

Write-Host "Embedded build identity: $label"
