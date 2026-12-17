$ErrorActionPreference = "Stop"
$PSNativeCommandUseErrorActionPreference = $true
$ScriptDirectory = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $ScriptDirectory
$Constants = Get-Content "src/hackman_control_deck/constants.py" -Raw
if ($Constants -notmatch 'APP_VERSION = "([^"]+)"') {
    throw "Unable to read APP_VERSION from constants.py"
}
$Version = $Matches[1]

python "scripts/build_base_firmware.py"
python -m pip install -e ".[dev]"
python -m PyInstaller `
    --noconfirm `
    --clean `
    --windowed `
    --name "HackMan3D Control Deck" `
    --icon "src/hackman_control_deck/assets/hcd_app_icon.ico" `
    --version-file "scripts/windows_version_info.txt" `
    --paths "src" `
    --add-data "src/hackman_control_deck/assets;hackman_control_deck/assets" `
    --collect-submodules pynput `
    run.py

function Find-InnoSetupCompiler {
    if ($env:HCD_ISCC -and (Test-Path -LiteralPath $env:HCD_ISCC)) {
        return $env:HCD_ISCC
    }

    $programFilesX86 = ${env:ProgramFiles(x86)}
    $candidates = @(
        (Join-Path $programFilesX86 "Inno Setup 7\ISCC.exe"),
        (Join-Path $env:ProgramFiles "Inno Setup 7\ISCC.exe"),
        (Join-Path $programFilesX86 "Inno Setup 6\ISCC.exe"),
        (Join-Path $env:ProgramFiles "Inno Setup 6\ISCC.exe"),
        (Join-Path $programFilesX86 "Inno Setup 5\ISCC.exe"),
        (Join-Path $env:ProgramFiles "Inno Setup 5\ISCC.exe"),
        (Join-Path $env:LOCALAPPDATA "Programs\Inno Setup 7\ISCC.exe"),
        (Join-Path $env:LOCALAPPDATA "Programs\Inno Setup 6\ISCC.exe"),
        "G:\install\Inno Setup 7\ISCC.exe",
        "G:\install\Inno Setup 6\ISCC.exe"
    )

    foreach ($candidate in $candidates) {
        if ($candidate -and (Test-Path -LiteralPath $candidate)) {
            return $candidate
        }
    }

    $fromPath = Get-Command "ISCC.exe" -ErrorAction SilentlyContinue
    if ($null -ne $fromPath) {
        return $fromPath.Source
    }

    return $null
}

$InnoSetup = Find-InnoSetupCompiler
if ($InnoSetup) {
    Write-Host "Using Inno Setup compiler: $InnoSetup"
    & $InnoSetup "/DMyAppVersion=$Version" "windows_installer.iss"
    $Installer = Join-Path $ScriptDirectory "dist\HackMan3D-Control-Deck-Windows-$Version-Setup.exe"
    if (-not (Test-Path -LiteralPath $Installer)) {
        throw "Inno Setup finished, but installer was not found at: $Installer"
    }
    Write-Host "Installer complete: dist\HackMan3D-Control-Deck-Windows-$Version-Setup.exe"
} else {
    Write-Warning @"
Inno Setup compiler (ISCC.exe) was not found. The portable application was built, but the installer was skipped.

Install Inno Setup 6/7 from https://jrsoftware.org/isdl.php
Or set HCD_ISCC to the full path of ISCC.exe, then re-run this script.
Example:
  `$env:HCD_ISCC = 'G:\install\Inno Setup 7\ISCC.exe'
"@
}

Write-Host "Portable application: dist\HackMan3D Control Deck\HackMan3D Control Deck.exe"
