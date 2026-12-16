[CmdletBinding()]
param(
    [switch]$SkipTests
)

$ErrorActionPreference = 'Stop'

# Open Watcom 2.0 is expected on PATH with its NT headers and libraries set up.
if (-not (Get-Command 'wcl386.exe' -ErrorAction SilentlyContinue)) {
    throw 'wcl386.exe not found. Configure the Open Watcom 2.0 NT environment.'
}

$root = $PSScriptRoot
$output = Join-Path $root 'out-legacy'
New-Item -ItemType Directory -Force -Path $output | Out-Null

# Package ASCII/CRLF for original Windows Notepad without changing Git text.
& (Join-Path $root 'Copy-WeaponsReference.ps1') -OutputDirectory $output

# WCL386 reads supplementary linker directives through an @file.
# Keep this generated file in the ignored output directory; the actual
# produced PE subsystem is validated below, not assumed from the flag.
Set-Content -LiteralPath (Join-Path $output 'xp-runtime.lnk') -Value 'runtime windows=5.01' -Encoding Ascii

# Generate the same build identity for modern and historical Win32 targets.
& (Join-Path $root 'tests\Test-BuildInfo.ps1')
& (Join-Path $root 'Write-BuildInfo.ps1') -OutputDirectory $output

function Invoke-Watcom {
    param([string[]]$Arguments, [string]$Description)

    & wcl386.exe @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "$Description failed (wcl386 exit code $LASTEXITCODE)."
    }
}

function Assert-TargetLabel {
    param([string]$ExePath, [string]$Target)

    # Verify the marker embedded in the linked binary, not merely a build
    # option passed to the compiler. The title retains DMS_BUILD_LABEL.
    $image = [System.Text.Encoding]::ASCII.GetString(
        [System.IO.File]::ReadAllBytes($ExePath))
    if (-not $image.Contains($Target)) {
        throw "Expected target label '$Target' missing from $ExePath."
    }
}

function Assert-LegacyPe {
    param([string]$ExePath, [switch]$XpProfile)

    # Check the bytes of the *linked* executable, not the requested flags.
    $reader = [System.IO.BinaryReader]::new([System.IO.File]::OpenRead($ExePath))
    try {
        if ($reader.BaseStream.Length -lt 256 -or $reader.ReadUInt16() -ne 0x5A4D) {
            throw 'Missing MZ executable header.'
        }

        $reader.BaseStream.Position = 0x3C
        $offset = [long]$reader.ReadUInt32()
        if ($offset -lt 64 -or $offset -gt $reader.BaseStream.Length - 24) {
            throw 'Invalid PE header offset.'
        }

        $reader.BaseStream.Position = $offset
        if ($reader.ReadUInt32() -ne 0x00004550) {
            throw 'Missing PE signature.'
        }

        if ($reader.ReadUInt16() -ne 0x014C) {
            throw 'Legacy Win32 build must be x86 (0x014C).'
        }

        $reader.BaseStream.Position = $offset + 20
        $optionalSize = $reader.ReadUInt16()
        if ($optionalSize -lt 70 -or
            $offset + 24 + $optionalSize -gt $reader.BaseStream.Length) {
            throw 'Invalid PE optional header size.'
        }

        $reader.BaseStream.Position = $offset + 24
        if ($reader.ReadUInt16() -ne 0x010B) {
            throw 'Legacy Win32 build must use PE32, not PE32+.'
        }

        $reader.BaseStream.Position = $offset + 24 + 48
        $major = [int]$reader.ReadUInt16()
        $minor = [int]$reader.ReadUInt16()

        $reader.BaseStream.Position = $offset + 24 + 68
        $kind = $reader.ReadUInt16()

        Write-Host "Legacy PE: machine=x86, format=PE32, subsystem=$kind, version=$major.$minor"

        if ($kind -ne 2) {
            throw 'Legacy build must use the Windows GUI subsystem.'
        }
        if ($XpProfile) {
            if ($major -ne 5 -or $minor -ne 1) {
                throw 'XP profile must have Windows GUI subsystem 5.01.'
            }
        } elseif ($major -gt 4) {
            throw 'Historical legacy builds must have GUI subsystem 4.x or older.'
        }
    }
    finally {
        $reader.Dispose()
    }
}

$probe = Join-Path $root 'core\dms_probe.c'
$format = Join-Path $root 'core\dms_format.c'
$level = Join-Path $root 'core\dms_level.c'
$d1Geometry = Join-Path $root 'core\dms_d1_geometry.c'
$d1Spatial = Join-Path $root 'core\dms_d1_spatial.c'
$d1Normal = Join-Path $root 'core\dms_d1_normal.c'
$d1Side = Join-Path $root 'core\dms_d1_side.c'
$d1Point = Join-Path $root 'core\dms_d1_point.c'
$d1PositionPolicy = Join-Path $root 'core\dms_d1_position_policy.c'
$d1Vertices = Join-Path $root 'core\dms_d1_vertices.c'
$mission = Join-Path $root 'core\dms_mission.c'
$d1Structure = Join-Path $root 'core\dms_d1_structure.c'
$d1Ai = Join-Path $root 'core\dms_d1_ai.c'
$d1Object = Join-Path $root 'core\dms_d1_object.c'
$d1Pig = Join-Path $root 'core\dms_d1_pig.c'
$d1Resources = Join-Path $root 'core\dms_d1_resources.c'
$fields = Join-Path $root 'core\dms_fields.c'
$d1EditIntegrity = Join-Path $root 'core\dms_d1_edit_integrity.c'
$d1Validation = Join-Path $root 'core\dms_d1_validation.c'
$d1Installation = Join-Path $root 'core\dms_d1_installation.c'
$d1EffectTiming = Join-Path $root 'core\dms_d1_effect_timing.c'
$fixed = Join-Path $root 'core\dms_fixed16.c'
$laser = Join-Path $root 'core\dms_laser_labels.c'
$saveName = Join-Path $root 'core\dms_save_name.c'
$pilot = Join-Path $root 'core\dms_pilot_slots.c'
$pilotDiscovery = Join-Path $root 'win32\dms_pilot_discovery.c'
$pilotDiscoveryTests = Join-Path $root 'tests\test_pilot_discovery_win32.c'
$gui = Join-Path $root 'win32\main.c'
$copyWriter = Join-Path $root 'win32\dms_save_copy.c'
$copyTests = Join-Path $root 'tests\test_save_copy_win32.c'
$replacementProbe = Join-Path $root 'tools\DmsReplaceProbe.c'
$tests = @(
    @{ Name = 'probe';  Source = Join-Path $root 'tests\test_probe.c' },
    @{ Name = 'format'; Source = Join-Path $root 'tests\test_formats.c' },
    @{ Name = 'fields'; Source = Join-Path $root 'tests\test_fields.c' },
    @{ Name = 'd1-edit-integrity'; Source = Join-Path $root 'tests\test_d1_edit_integrity.c' },
    @{ Name = 'd1-validation'; Source = Join-Path $root 'tests\test_d1_validation.c' },
    @{ Name = 'd1-effect-timing'; Source = Join-Path $root 'tests\test_d1_effect_timing.c' },
    @{ Name = 'level';  Source = Join-Path $root 'tests\test_level.c' },
    @{ Name = 'mission'; Source = Join-Path $root 'tests\test_mission.c' },
    @{ Name = 'd1-structure'; Source = Join-Path $root 'tests\test_d1_structure.c' },
    @{ Name = 'd1-ai'; Source = Join-Path $root 'tests\test_d1_ai.c' },
    @{ Name = 'd1-object'; Source = Join-Path $root 'tests\test_d1_object.c' },
    @{ Name = 'd1-pig'; Source = Join-Path $root 'tests\test_d1_pig.c' },
    @{ Name = 'd1-resources'; Source = Join-Path $root 'tests\test_d1_resources.c' },
    @{ Name = 'd1-geometry'; Source = Join-Path $root 'tests\test_d1_geometry.c' },
    @{ Name = 'd1-spatial'; Source = Join-Path $root 'tests\test_d1_spatial.c' },
    @{ Name = 'd1-normal'; Source = Join-Path $root 'tests\test_d1_normal.c' },
    @{ Name = 'd1-side'; Source = Join-Path $root 'tests\test_d1_side.c' },
    @{ Name = 'd1-point'; Source = Join-Path $root 'tests\test_d1_point.c' },
    @{ Name = 'd1-position-policy'; Source = Join-Path $root 'tests\test_d1_position_policy.c' },
    @{ Name = 'd1-vertices'; Source = Join-Path $root 'tests\test_d1_vertices.c' },
    @{ Name = 'fixed';  Source = Join-Path $root 'tests\test_fixed16.c' },
    @{ Name = 'laser';  Source = Join-Path $root 'tests\test_laser_labels.c' },
    @{ Name = 'name';   Source = Join-Path $root 'tests\test_save_name.c' },
    @{ Name = 'pilot';  Source = Join-Path $root 'tests\test_pilot_slots.c' }
)

Push-Location $output
try {
    foreach ($test in $tests) {
        $name = "dms-$($test.Name)-tests.exe"
        $sources = @($probe, $format, $test.Source)
        if ($test.Name -eq 'd1-effect-timing') {
            $sources = @($d1EffectTiming, $test.Source)
        }
        if ($test.Name -eq 'd1-validation') {
            $sources = @($d1Validation, $d1PositionPolicy, $d1EditIntegrity, $d1EffectTiming, $d1Installation, $test.Source)
        }
        if ($test.Name -eq 'd1-edit-integrity') {
            $sources = @($d1EditIntegrity, $test.Source)
        }
        if ($test.Name -eq 'fields') {
            $sources = @($probe, $format, $fields, $fixed, $d1EditIntegrity, $test.Source)
        }
        if ($test.Name -eq 'level') {
            $sources = @($level, $d1Geometry, $test.Source)
        }
        if ($test.Name -eq 'mission') {
            $sources = @($mission, $level, $d1Geometry, $test.Source)
        }
        if ($test.Name -eq 'd1-structure') {
            $sources = @($d1Structure, $d1Ai, $d1Object, $d1Pig, $d1Resources, $level, $d1Geometry, $d1Vertices, $d1Normal, $d1Side, $d1Point, $d1PositionPolicy, $d1EditIntegrity, $d1Validation, $d1EffectTiming, $mission, $d1Installation, $test.Source)
        }
        if ($test.Name -eq 'd1-ai') {
            $sources = @($d1Ai, $test.Source)
        }
        if ($test.Name -eq 'd1-object') {
            $sources = @($d1Object, $test.Source)
        }
        if ($test.Name -eq 'd1-pig') {
            $sources = @($d1Pig, $test.Source)
        }
        if ($test.Name -eq 'd1-vertices') {
            $sources = @($d1Vertices, $test.Source)
        }
        if ($test.Name -eq 'd1-normal') {
            $sources = @($d1Normal, $test.Source)
        }
        if ($test.Name -eq 'd1-side') {
            $sources = @($d1Normal, $d1Side, $test.Source)
        }
        if ($test.Name -eq 'd1-position-policy') {
            $sources = @($d1PositionPolicy, $test.Source)
        }
        if ($test.Name -eq 'd1-point') {
            $sources = @($d1Normal, $d1Side, $d1Point, $test.Source)
        }
        if ($test.Name -eq 'd1-spatial') {
            $sources = @($d1Spatial, $test.Source)
        }
        if ($test.Name -eq 'd1-geometry') {
            $sources = @($d1Geometry, $test.Source)
        }
        if ($test.Name -eq 'd1-resources') {
            $sources = @($d1Resources, $test.Source)
        }
        if ($test.Name -eq 'fixed') {
            $sources = @($fixed, $test.Source)
        }
        if ($test.Name -eq 'laser') {
            $sources = @($laser, $test.Source)
        }
        if ($test.Name -eq 'name') {
            $sources = @($saveName, $test.Source)
        }
        if ($test.Name -eq 'pilot') {
            $sources = @($probe, $format, $pilot, $test.Source)
        }

        Invoke-Watcom -Arguments (@('-zq', '-bt=nt', '-l=nt', "-fe=$name") + $sources) -Description "$name compilation"

        if (-not $SkipTests) {
            & (Join-Path $output $name)
            if ($LASTEXITCODE -ne 0) {
                throw "$name regression tests failed."
            }
        }
    }

    # Run real Win32 filesystem tests: CREATE_NEW, source immutability,
    # exact one-byte diff for D1/D2, and destination collision handling.
    Invoke-Watcom -Arguments (@('-zq', '-bt=nt', '-l=nt',
                                '-fe=dms-save-copy-tests.exe', '-dDMS_SAVE_COPY_TESTING',
                                $probe, $format, $fields, $fixed, $copyWriter,
                                $copyTests)) -Description 'Win32 save-copy integration tests build'
    if (-not $SkipTests) {
        & (Join-Path $output 'dms-save-copy-tests.exe') --run-all-ci
        if ($LASTEXITCODE -ne 0) {
            throw 'Win32 save-copy integration tests failed.'
        }
        & (Join-Path $output 'dms-save-copy-tests.exe') --native-only
        if ($LASTEXITCODE -ne 0) {
            throw 'Isolated native NTFS Save/Restore tests failed.'
        }
    }

    Invoke-Watcom -Arguments (@('-zq', '-bt=nt', '-l=nt',
                                '-fe=dms-pilot-discovery-tests.exe',
                                $probe, $format, $pilot, $pilotDiscovery,
                                $pilotDiscoveryTests)) -Description 'Pilot directory integration tests build'
    if (-not $SkipTests) {
        & (Join-Path $output 'dms-pilot-discovery-tests.exe')
        if ($LASTEXITCODE -ne 0) {
            throw 'Win32 pilot discovery integration tests failed.'
        }
    }

    # Separate console probes for the two NT-class targets. They load
    # ReplaceFileA and MoveFileExA via GetProcAddress, never as mandatory
    # imports in the production editor or the legacy Win9x profile.
    Invoke-Watcom -Arguments (@('-zq', '-bt=nt', '-l=nt',
                                '-fe=DmsReplaceProbe_w2k.exe',
                                $replacementProbe, 'advapi32.lib')) -Description 'W2K NTFS replacement probe build'
    Invoke-Watcom -Arguments (@('-zq', '-bt=nt', '-l=nt',
                                '-dWINVER=0x0501', '-d_WIN32_WINNT=0x0501',
                                '@xp-runtime.lnk',
                                '-fe=DmsReplaceProbe_xp.exe',
                                $replacementProbe, 'advapi32.lib')) -Description 'XP NTFS replacement probe build'

    if (-not $SkipTests) {
        # These execute on the Windows 2022 CI machine, NOT on historical
        # Windows 2000/XP. Those runs require the user VM checklist.
        & (Join-Path $output 'DmsReplaceProbe_w2k.exe') --run $output
        if ($LASTEXITCODE -ne 0) {
            throw 'W2K-profile replacement probe failed on CI host.'
        }
        & (Join-Path $output 'DmsReplaceProbe_xp.exe') --run $output
        if ($LASTEXITCODE -ne 0) {
            throw 'XP-profile replacement probe failed on CI host.'
        }
    }

    # The legacy variant intentionally has no embedded DPI manifest.
    # Do not add the modern SDK resource/linker, which breaks old-OS targeting.
    Invoke-Watcom -Arguments (@('-zq', '-bt=nt', '-l=nt_win', '-dDMS_TARGET_W2K', '-fe=DmsEditor_w2k.exe', "-i=$output",
                               $probe, $format, $fields, $fixed, $laser, $saveName, $pilot, $pilotDiscovery, $copyWriter, $gui)) -Description 'Legacy Win32 GUI compilation'

    $exe = Join-Path $output 'DmsEditor_w2k.exe'
    if (-not (Test-Path -LiteralPath $exe -PathType Leaf)) {
        throw 'Legacy executable was not produced.'
    }
    Assert-LegacyPe -ExePath $exe
    Assert-TargetLabel -ExePath $exe -Target 'W2K'

    # The Win95 linker profile is distinct from the known-working NT/Win2000
    # profile. Both use the identical independent C89 core and Win32 GUI.
    Invoke-Watcom -Arguments (@('-zq', '-bt=nt', '-l=win95', '-dDMS_TARGET_WIN9XNT4',
                               '-fe=DmsEditor_w9xnt4.exe', "-i=$output",
                               $probe, $format, $fields, $fixed, $laser, $saveName, $pilot, $pilotDiscovery, $copyWriter, $gui)) -Description 'Win9x-targeted GUI compilation'

    $win9xExe = Join-Path $output 'DmsEditor_w9xnt4.exe'
    if (-not (Test-Path -LiteralPath $win9xExe -PathType Leaf)) {
        throw 'Win9x-targeted executable was not produced.'
    }
    Assert-LegacyPe -ExePath $win9xExe
    Assert-TargetLabel -ExePath $win9xExe -Target '9x/NT4'

    # XP uses the same C89 parser, Win32 UI and byte-verifying writer.
    # The @file is the documented way to pass a supplementary WLINK
    # runtime directive through WCL386 without changing the other profiles.
    Invoke-Watcom -Arguments (@('-zq', '-bt=nt', '-l=nt_win',
                                '-dWINVER=0x0501', '-d_WIN32_WINNT=0x0501',
                                '-dDMS_TARGET_XP',
                                '@xp-runtime.lnk', '-fe=DmsEditor_xp.exe',
                                "-i=$output",
                                $probe, $format, $fields, $fixed, $laser, $saveName,
                                $pilot, $pilotDiscovery, $copyWriter, $gui)) -Description 'Windows XP GUI compilation'

    $xpExe = Join-Path $output 'DmsEditor_xp.exe'
    if (-not (Test-Path -LiteralPath $xpExe -PathType Leaf)) {
        throw 'Windows XP executable was not produced.'
    }
    Assert-LegacyPe -ExePath $xpExe -XpProfile
    Assert-TargetLabel -ExePath $xpExe -Target 'XP'

    # A correct PE header does not mean WM_CREATE can initialize the GUI.
    # Exercise all real Win32 child controls without showing a dialog.
    if (-not $SkipTests) {
        & (Join-Path $root 'tests\Test-GuiStartup.ps1') -ExePaths @(
            $win9xExe, $exe, $xpExe
        )
        if (-not $?) {
            throw 'Legacy Win32 GUI startup smoke tests failed.'
        }
    }

    Write-Host 'Windows XP candidate: DmsEditor_xp.exe (subsystem 5.01; runtime unverified).'
    Write-Host 'Win2000-tested profile: DmsEditor_w2k.exe (nt_win).'
    Write-Host 'Win9x/NT4 profile: DmsEditor_w9xnt4.exe (win95; startup tested).'
    Write-Host 'All three PE headers passed; complete per-OS filesystem behavior remains UNVERIFIED.'
}
finally {
    Pop-Location
}
