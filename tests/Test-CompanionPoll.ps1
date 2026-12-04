$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$source = Get-Content (Join-Path $root 'main\goopad.c') -Raw
$worker = [regex]::Match($source, '(?ms)^static unsigned monitor_interval_ms\(.*?(?=^static esp_err_t time_handler\()')
if (-not $worker.Success) { throw 'Companion worker not found' }
$save = [regex]::Match($source, '(?ms)^static esp_err_t config_post_handler\(.*?(?=^static esp_err_t password_post_handler\()')
if (-not $save.Success) { throw 'Configuration save handler not found' }
$testDir = Join-Path $root ('build\companion-poll-' + [guid]::NewGuid())
New-Item -ItemType Directory -Path $testDir -Force | Out-Null
$include = Join-Path $testDir 'companion_worker.inc'
$executable = Join-Path $testDir 'test_companion_poll.exe'
try {
    [IO.File]::WriteAllText($include, $worker.Value)
    [IO.File]::WriteAllText((Join-Path $testDir 'config_save.inc'), $save.Value)
    & zig cc -std=c11 -Wall -Wextra -Werror -I $testDir `
        -I (Join-Path $root 'managed_components\espressif__cjson\cJSON') `
        (Join-Path $PSScriptRoot 'test_companion_poll.c') `
        (Join-Path $root 'managed_components\espressif__cjson\cJSON\cJSON.c') -o $executable
    if ($LASTEXITCODE -ne 0) { throw 'Companion poll compilation failed' }
    & $executable
    if ($LASTEXITCODE -ne 0) { throw 'Companion poll regression failed' }
} finally {
    Remove-Item -LiteralPath $testDir -Recurse -Force -ErrorAction SilentlyContinue
}
