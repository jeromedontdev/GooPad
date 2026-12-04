$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$source = Get-Content (Join-Path $root 'main\goopad_ui.c') -Raw
$update = [regex]::Match($source, '(?ms)^static void update_widgets\(void\).*?^\}')
if (-not $update.Success) { throw 'Widget update function not found' }
$worker = Get-Content (Join-Path $root 'main\goopad.c') -Raw
$loop = [regex]::Match($worker, '(?s)unsigned first_widget = next_widget;.*?(?=\s+cJSON \*item)')
$admission = [regex]::Match($worker, '(?s)if \(!url\[0\] \|\| fetched.*?next\[i\] = now \+ interval;')
if (-not $loop.Success -or -not $admission.Success) { throw 'Widget scheduling blocks not found' }
$temporary = Join-Path ([IO.Path]::GetTempPath()) ('goopad-widget-test-' + [guid]::NewGuid())
New-Item -ItemType Directory -Path $temporary | Out-Null
try {
    Set-Content (Join-Path $temporary 'update.inc') $update.Value -Encoding utf8
    $schedule = @"
static int poll_cycle(void)
{
    bool fetched = false;
    int selected = -1;
    $($loop.Value)
        const char *url = urls[i], *kind = kinds[i];
        int interval = intervals[i];
        $($admission.Value)
        selected = (int)i;
    }
    return selected;
}
"@
    Set-Content (Join-Path $temporary 'schedule.inc') $schedule -Encoding utf8
    $executable = Join-Path $temporary 'test.exe'
    & zig cc -std=c11 -Wall -Wextra -Werror -I $temporary (Join-Path $PSScriptRoot 'test_widget_refresh.c') -o $executable
    if ($LASTEXITCODE -ne 0) { throw 'Widget refresh harness compilation failed' }
    & $executable
    if ($LASTEXITCODE -ne 0) { throw 'Widget refresh regression failed' }
} finally {
    Remove-Item -LiteralPath $temporary -Recurse -Force
}
