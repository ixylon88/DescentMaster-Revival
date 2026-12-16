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

# Package ASCII/CRLF for original Windows Notepad without changing Git text.
& (Join-Path $root 'Copy-WeaponsReference.ps1') -OutputDirectory $output

# Generate the same build identity for modern and historical Win32 targets.
& (Join-Path $root 'tests\Test-BuildInfo.ps1')
& (Join-Path $root 'Write-BuildInfo.ps1') -OutputDirectory $output

Push-Location $output
try {
    $core = Join-Path $root 'core\dms_probe.c'
    $format = Join-Path $root 'core\dms_format.c'
    $level = Join-Path $root 'core\dms_level.c'
    $levelTests = Join-Path $root 'tests\test_level.c'
    $d1Geometry = Join-Path $root 'core\dms_d1_geometry.c'
    $d1GeometryTests = Join-Path $root 'tests\test_d1_geometry.c'
    $d1Spatial = Join-Path $root 'core\dms_d1_spatial.c'
    $d1SpatialTests = Join-Path $root 'tests\test_d1_spatial.c'
    $d1Normal = Join-Path $root 'core\dms_d1_normal.c'
    $d1NormalTests = Join-Path $root 'tests\test_d1_normal.c'
    $d1Side = Join-Path $root 'core\dms_d1_side.c'
    $d1SideTests = Join-Path $root 'tests\test_d1_side.c'
    $d1Point = Join-Path $root 'core\dms_d1_point.c'
    $d1PointTests = Join-Path $root 'tests\test_d1_point.c'
    $d1PositionPolicy = Join-Path $root 'core\dms_d1_position_policy.c'
    $d1PositionPolicyTests = Join-Path $root 'tests\test_d1_position_policy.c'
    $d1Vertices = Join-Path $root 'core\dms_d1_vertices.c'
    $d1VerticesTests = Join-Path $root 'tests\test_d1_vertices.c'
    $mission = Join-Path $root 'core\dms_mission.c'
    $missionTests = Join-Path $root 'tests\test_mission.c'
    $d1Structure = Join-Path $root 'core\dms_d1_structure.c'
    $d1StructureTests = Join-Path $root 'tests\test_d1_structure.c'
    $readScope = Join-Path $root 'platform\dms_read_scope.c'
    $readScopeTests = Join-Path $root 'tests\test_read_scope.c'
    $d1Ai = Join-Path $root 'core\dms_d1_ai.c'
    $d1AiTests = Join-Path $root 'tests\test_d1_ai.c'
    $d1Object = Join-Path $root 'core\dms_d1_object.c'
    $d1ObjectTests = Join-Path $root 'tests\test_d1_object.c'
    $d1Pig = Join-Path $root 'core\dms_d1_pig.c'
    $d1PigTests = Join-Path $root 'tests\test_d1_pig.c'
    $d1Resources = Join-Path $root 'core\dms_d1_resources.c'
    $d1ResourcesTests = Join-Path $root 'tests\test_d1_resources.c'
    $fields = Join-Path $root 'core\dms_fields.c'
    $fixed = Join-Path $root 'core\dms_fixed16.c'
    $fixedTests = Join-Path $root 'tests\test_fixed16.c'
    $laser = Join-Path $root 'core\dms_laser_labels.c'
    $saveName = Join-Path $root 'core\dms_save_name.c'
    $pilot = Join-Path $root 'core\dms_pilot_slots.c'
    $pilotTests = Join-Path $root 'tests\test_pilot_slots.c'
    $pilotDiscovery = Join-Path $root 'win32\dms_pilot_discovery.c'
    $pilotDiscoveryTests = Join-Path $root 'tests\test_pilot_discovery_win32.c'
    $saveNameTests = Join-Path $root 'tests\test_save_name.c'
    $laserTests = Join-Path $root 'tests\test_laser_labels.c'
    $fieldsTests = Join-Path $root 'tests\test_fields.c'
    $d1EditIntegrity = Join-Path $root 'core\dms_d1_edit_integrity.c'
    $d1EditIntegrityTests = Join-Path $root 'tests\test_d1_edit_integrity.c'
    $d1Validation = Join-Path $root 'core\dms_d1_validation.c'
    $d1Installation = Join-Path $root 'core\dms_d1_installation.c'
    $d1ValidationTests = Join-Path $root 'tests\test_d1_validation.c'
    $d1EffectTiming = Join-Path $root 'core\dms_d1_effect_timing.c'
    $d1EffectTimingTests = Join-Path $root 'tests\test_d1_effect_timing.c'
    $formatTests = Join-Path $root 'tests\test_formats.c'
    $tests = Join-Path $root 'tests\test_probe.c'
    $gui = Join-Path $root 'win32\main.c'
    $copyWriter = Join-Path $root 'win32\dms_save_copy.c'
    $copyTests = Join-Path $root 'tests\test_save_copy_win32.c'
    $replacementProbe = Join-Path $root 'tools\DmsReplaceProbe.c'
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

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $d1Vertices $d1VerticesTests /Fe:dms-d1-vertices-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'C89 D1 vertex reader test build failed.' }
    if (-not $SkipTests) {
        & .\dms-d1-vertices-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'C89 D1 vertex reader tests failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $d1Normal $d1NormalTests /Fe:dms-d1-normal-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'C89 D1 normal test build failed.' }
    if (-not $SkipTests) {
        & .\dms-d1-normal-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'C89 D1 normal tests failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $d1Normal $d1Side $d1SideTests /Fe:dms-d1-side-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'C89 D1 side test build failed.' }
    if (-not $SkipTests) {
        & .\dms-d1-side-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'C89 D1 side tests failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $d1Normal $d1Side $d1Point $d1PointTests /Fe:dms-d1-point-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'C89 D1 point test build failed.' }
    if (-not $SkipTests) {
        & .\dms-d1-point-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'C89 D1 point tests failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $d1Spatial $d1SpatialTests /Fe:dms-d1-spatial-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'C89 D1 spatial test build failed.' }
    if (-not $SkipTests) {
        & .\dms-d1-spatial-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'C89 D1 spatial tests failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $d1Geometry $d1GeometryTests /Fe:dms-d1-geometry-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'C89 D1 geometry test build failed.' }
    if (-not $SkipTests) {
        & .\dms-d1-geometry-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'C89 D1 geometry tests failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $level $d1Geometry $levelTests /Fe:dms-level-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'C89 level metadata test build failed.' }
    if (-not $SkipTests) {
        & .\dms-level-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'C89 level metadata tests failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $mission $level $d1Geometry $missionTests /Fe:dms-mission-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'C89 mission target test build failed.' }
    if (-not $SkipTests) {
        & .\dms-mission-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'C89 mission target tests failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $d1Ai $d1AiTests /Fe:dms-d1-ai-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'C89 D1 AI test build failed.' }
    if (-not $SkipTests) {
        & .\dms-d1-ai-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'C89 D1 AI tests failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $d1Object $d1ObjectTests /Fe:dms-d1-object-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'C89 D1 object test build failed.' }
    if (-not $SkipTests) {
        & .\dms-d1-object-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'C89 D1 object tests failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $d1Pig $d1PigTests /Fe:dms-d1-pig-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'C89 D1 PIG test build failed.' }
    if (-not $SkipTests) {
        & .\dms-d1-pig-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'C89 D1 PIG tests failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $d1Resources $d1ResourcesTests /Fe:dms-d1-resources-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'C89 D1 resource test build failed.' }
    if (-not $SkipTests) {
        & .\dms-d1-resources-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'C89 D1 resource tests failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $d1PositionPolicy $d1PositionPolicyTests /Fe:dms-d1-position-policy-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'C89 D1 position policy test build failed.' }
    if (-not $SkipTests) {
        & .\dms-d1-position-policy-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'C89 D1 position policy tests failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $d1EffectTiming $d1EffectTimingTests /Fe:dms-d1-effect-timing-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'D1 effect timing test build failed.' }
    if (-not $SkipTests) {
        & .\dms-d1-effect-timing-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'D1 effect timing tests failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $d1Validation $d1EditIntegrity $d1PositionPolicy $d1EffectTiming $d1Installation $d1ValidationTests /Fe:dms-d1-validation-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'C89 D1 validation orchestration test build failed.' }
    if (-not $SkipTests) {
        & .\dms-d1-validation-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'C89 D1 validation orchestration tests failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $d1Structure $d1Ai $d1Object $d1Pig $d1Resources $level $d1Geometry $d1Vertices $d1Normal $d1Side $d1Point $d1PositionPolicy $d1EditIntegrity $d1Validation $d1EffectTiming $mission $d1Installation $readScope $readScopeTests $d1StructureTests /DDMS_NATIVE_READ_SCOPE /Fe:dms-d1-structure-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'C89 D1 structure test build failed.' }
    if (-not $SkipTests) {
        & .\dms-d1-structure-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'C89 D1 structure tests failed.' }
        & .\dms-d1-structure-tests.exe --scope-self-test
        if ($LASTEXITCODE -ne 0) { throw 'Native read scope tests failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $d1EditIntegrity $d1EditIntegrityTests /Fe:dms-d1-edit-integrity-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'C89 D1 edit integrity test build failed.' }
    if (-not $SkipTests) {
        & .\dms-d1-edit-integrity-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'C89 D1 edit integrity tests failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $core $format $fields $fixed $d1EditIntegrity $fieldsTests /Fe:dms-fields-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'C89 fields test build failed.' }

    if (-not $SkipTests) {
        & .\dms-fields-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'C89 fields tests failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $laser $laserTests /Fe:dms-laser-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'C89 laser-label test build failed.' }

    if (-not $SkipTests) {
        & .\dms-laser-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'C89 laser-label tests failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS /DDMS_SAVE_COPY_TESTING $core $format $fields $fixed $copyWriter $copyTests /Fe:dms-save-copy-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'Win32 save-copy integration test build failed.' }

    if (-not $SkipTests) {
        & .\dms-save-copy-tests.exe --run-all-ci
        if ($LASTEXITCODE -ne 0) { throw 'Win32 save-copy integration tests failed.' }
        & .\dms-save-copy-tests.exe --native-only
        if ($LASTEXITCODE -ne 0) { throw 'Isolated native NTFS Save/Restore tests failed.' }
    }

    # Independent W2K/XP NTFS capability and failure-path probe. This
    # experiment is NOT linked into DmsEditor32.exe or its Save writer.
    # Windows CI runs only on the 2022 host; historical VM tests are separate.
    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $replacementProbe /Fe:DmsReplaceProbe_modern.exe /link advapi32.lib
    if ($LASTEXITCODE -ne 0) { throw 'NTFS replacement probe build failed.' }
    if (-not $SkipTests) {
        & .\DmsReplaceProbe_modern.exe --run $output
        if ($LASTEXITCODE -ne 0) { throw 'Modern-host NTFS probe failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $saveName $saveNameTests /Fe:dms-name-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'C89 save-name test build failed.' }

    if (-not $SkipTests) {
        & .\dms-name-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'C89 save-name tests failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $fixed $fixedTests /Fe:dms-fixed-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'C89 fixed-point test build failed.' }
    if (-not $SkipTests) {
        & .\dms-fixed-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'C89 fixed-point tests failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $core $format $pilot $pilotTests /Fe:dms-pilot-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'C89 pilot test build failed.' }
    if (-not $SkipTests) {
        & .\dms-pilot-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'C89 pilot tests failed.' }
    }

    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS $core $format $pilot $pilotDiscovery $pilotDiscoveryTests /Fe:dms-pilot-discovery-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'Win32 pilot discovery test compilation failed.' }
    if (-not $SkipTests) {
        & .\dms-pilot-discovery-tests.exe
        if ($LASTEXITCODE -ne 0) { throw 'Win32 pilot discovery integration tests failed.' }
    }

    # Resource ID 1, type 24 is the conventional embedded executable manifest.
    & rc.exe /nologo "/I$resourceDir" /fo app.res $resource
    if ($LASTEXITCODE -ne 0) { throw 'Win32 manifest resource compilation failed.' }

    # Compile C sources separately: /TC must not treat the binary .res as C.
    & cl.exe /nologo /W4 /TC /MT /D_CRT_SECURE_NO_WARNINGS /DDMS_TARGET_MODERN "/I$output" /c $core $format $fields $fixed $laser $saveName $pilot $pilotDiscovery $copyWriter $gui
    if ($LASTEXITCODE -ne 0) { throw 'Win32 source compilation failed.' }

    # Modern MSVC x86 cannot target Windows 4.0 (LNK4010 silently selects 6.0).
    # Request its lowest supported Win32 GUI subsystem, not a legacy-OS build.
    & link.exe /nologo /OUT:DmsEditor32.exe /SUBSYSTEM:WINDOWS,5.01 /MANIFEST:NO dms_probe.obj dms_format.obj dms_fields.obj dms_fixed16.obj dms_laser_labels.obj dms_save_name.obj dms_pilot_slots.obj dms_pilot_discovery.obj dms_save_copy.obj main.obj app.res user32.lib kernel32.lib gdi32.lib comdlg32.lib shell32.lib
    if ($LASTEXITCODE -ne 0) { throw 'Win32 application link failed.' }

    # Read the generated PE header, never assume the linker honored its flags.
    $exePath = Join-Path $output 'DmsEditor32.exe'
    $imageText = [System.Text.Encoding]::ASCII.GetString(
        [System.IO.File]::ReadAllBytes($exePath))
    if (-not $imageText.Contains('Win10/11')) {
        throw 'Modern EXE is missing the Win10/11 build-target marker.'
    }
    $peReader = [System.IO.BinaryReader]::new([System.IO.File]::OpenRead($exePath))
    try {
        if ($peReader.BaseStream.Length -lt 0x100 -or $peReader.ReadUInt16() -ne 0x5A4D) {
            throw 'Built EXE has no valid DOS MZ header.'
        }

        $peReader.BaseStream.Position = 0x3C
        $peOffset = [long]$peReader.ReadUInt32()
        if ($peOffset -gt $peReader.BaseStream.Length - 24) {
            throw 'Built EXE has an invalid PE header offset.'
        }

        $peReader.BaseStream.Position = $peOffset
        if ($peReader.ReadUInt32() -ne 0x00004550 -or
            $peReader.ReadUInt16() -ne 0x014C) {
            throw 'Built EXE is not a PE32 x86 executable.'
        }

        $peReader.BaseStream.Position = $peOffset + 20
        $optionalHeaderSize = $peReader.ReadUInt16()
        if ($optionalHeaderSize -lt 70 -or
            $peOffset + 24 + $optionalHeaderSize -gt $peReader.BaseStream.Length) {
            throw 'Built EXE has an incomplete PE optional header.'
        }

        $peReader.BaseStream.Position = $peOffset + 24
        if ($peReader.ReadUInt16() -ne 0x010B) {
            throw 'Built EXE does not use the PE32 optional-header format.'
        }

        $peReader.BaseStream.Position = $peOffset + 24 + 48
        $subsystemMajor = $peReader.ReadUInt16()
        $subsystemMinor = $peReader.ReadUInt16()
        $peReader.BaseStream.Position = $peOffset + 24 + 68
        $subsystemKind = $peReader.ReadUInt16()

        if ($subsystemKind -ne 2 -or $subsystemMajor -ne 5 -or $subsystemMinor -ne 1) {
            throw "Unexpected PE subsystem: type $subsystemKind, version $subsystemMajor.$subsystemMinor (expected Windows GUI 5.1)."
        }
    }
    finally {
        $peReader.Dispose()
    }

    Write-Host 'Verified PE32/x86 Windows GUI subsystem version 5.01.'

    # Verify the *built EXE*, not just the source XML.
    $manifestArgument = '/inputresource:' + (Join-Path $output 'DmsEditor32.exe') + ';#1'
    & mt.exe -nologo $manifestArgument '-out:embedded-manifest.xml'
    if ($LASTEXITCODE -ne 0) { throw 'Built EXE has no readable embedded manifest.' }

    $embeddedManifest = Get-Content -LiteralPath 'embedded-manifest.xml' -Raw
    if ($embeddedManifest -notmatch '<dpiAware(?:\s[^>]*)?>\s*true\s*</dpiAware>') {
        throw 'The embedded EXE manifest is missing dpiAware=true.'
    }

    # Confirm that the compiled UI can actually create its main window
    # and all page controls. This catches regressions where WM_CREATE fails
    # despite a successful C89, linker and PE-header check.
    if (-not $SkipTests) {
        & (Join-Path $root 'tests\Test-GuiStartup.ps1') -ExePaths @($exePath)
        if (-not $?) {
            throw 'Modern Win32 GUI startup smoke test failed.'
        }
    }

    Write-Host 'Built modern/out/DmsEditor32.exe (read-only, system-DPI aware).'
    Write-Host 'Verified embedded DPI manifest (RT_MANIFEST, ID 1).'
    Write-Host 'No additional runtime DLLs are intentionally linked; inspect imports before retro-OS compatibility claims.'
}
finally {
    Pop-Location
}
