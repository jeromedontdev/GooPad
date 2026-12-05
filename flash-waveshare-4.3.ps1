#Requires -Version 5.0
<#
.SYNOPSIS
Flash corrected firmware to Waveshare ESP32-S3-Touch-LCD-4.3 and monitor output

.DESCRIPTION
This script flashes the GooPad firmware to the Waveshare 4.3 board via COM32 (USB SERIAL JTAG)
and monitors the boot output. The device must be replugged before running this script.

.EXAMPLE
.\flash-waveshare-4.3.ps1
#>

$ErrorActionPreference = "Stop"

# Setup ESP-IDF environment
$espIdfPath = "C:\esp\v6.1\esp-idf"
$exportScript = Join-Path $espIdfPath "export.ps1"

Write-Host "Setting up ESP-IDF environment..." -ForegroundColor Cyan
if (-not (Test-Path $exportScript)) {
    Write-Error "ESP-IDF not found at $espIdfPath"
    exit 1
}

& $exportScript | Out-Null

# Change to project directory
$projectPath = "C:\Users\Jerome\OneDrive\Documents\Projects\GooPad"
Set-Location $projectPath

Write-Host "`nProject directory: $projectPath" -ForegroundColor Cyan

# Check for binary
$binPath = "build-waveshare\GooPad.bin"
if (-not (Test-Path $binPath)) {
    Write-Error "Firmware binary not found at $binPath"
    Write-Host "Run: idf.py -B build-waveshare -DGOOPAD_BOARD_DIR=(resolved full path) build"
    exit 1
}

$binSize = (Get-Item $binPath).Length
Write-Host "✓ Firmware binary found: $binSize bytes" -ForegroundColor Green

# Flash firmware
Write-Host "`nFlashing firmware to COM32..." -ForegroundColor Cyan
Write-Host "Command: python -m esptool --chip esp32s3 -p COM32 -b 460800 write-flash 0x0 `"$binPath`"" -ForegroundColor DarkGray

try {
    & python -m esptool --chip esp32s3 -p COM32 -b 460800 write-flash 0x0 $binPath
    if ($LASTEXITCODE -ne 0) {
        Write-Error "Flash failed with exit code $LASTEXITCODE"
        exit 1
    }
} catch {
    Write-Error "Flash command failed: $_"
    exit 1
}

Write-Host "`n✓ Flash successful! Device is rebooting..." -ForegroundColor Green
Start-Sleep -Seconds 3

# Monitor output
Write-Host "`nOpening serial monitor on COM32..." -ForegroundColor Cyan
Write-Host "Press Ctrl+] to exit monitor" -ForegroundColor DarkGray

idf.py -B build-waveshare -p COM32 monitor

Write-Host "`nMonitor closed." -ForegroundColor Cyan
