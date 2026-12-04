$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$source = Get-Content (Join-Path $root 'main\goopad_ui.c') -Raw
$update = [regex]::Match($source, '(?ms)^static void update_widgets\(void\).*?^\}')
if (-not $update.Success) { throw 'Widget update function not found' }
$temporary = Join-Path ([IO.Path]::GetTempPath()) ('goopad-widget-test-' + [guid]::NewGuid())
New-Item -ItemType Directory -Path $temporary | Out-Null
try {
    Set-Content (Join-Path $temporary 'update.inc') $update.Value -Encoding utf8
    $executable = Join-Path $temporary 'test.exe'
    & zig cc -std=c11 -Wall -Wextra -Werror -I $temporary (Join-Path $PSScriptRoot 'test_widget_refresh.c') -o $executable
    if ($LASTEXITCODE -ne 0) { throw 'Widget refresh harness compilation failed' }
    & $executable
    if ($LASTEXITCODE -ne 0) { throw 'Widget refresh regression failed' }
} finally {
    Remove-Item -LiteralPath $temporary -Recurse -Force
}
