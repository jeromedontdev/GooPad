$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$worker = Get-Content (Join-Path $root 'main\goopad.c') -Raw
$patterns = @{
    'state' = '(?s)typedef struct \{\s+int64_t attempted\[4\];.*?\} live_refresh_t;'
    'loop' = '(?s)unsigned first_widget = next_widget;.*?(?=\s+cJSON \*item)'
    'admission' = '(?s)unsigned source = sources;.*?next_widget = \(i \+ 1\) % 32;'
    'complete' = '(?s)refresh\[i\]\.attempted\[source\] = esp_timer_get_time\(\) / 1000000;.*?next\[i\] = 0;'
    'publish' = '(?s)if \(valid_data\) \{\s+refresh\[i\]\.good\[source\].*?(?=\s+xSemaphoreGive\(s_config_lock\);\s+cJSON_Delete\(payload\);)'
    'rotate' = '(?s)if \(sources > 1 && now >= refresh\[i\]\.rotate_at\).*?(?=\s+if \(home_state)'
    'home' = '(?s)if \(home_state && refresh\[i\]\.home_revision != home_revision\).*?(?=\s+bool good)'
    'home-response' = '(?s)strlcpy\(text, "Home unavailable".*?(?=\s+\} else if \(payload && !strcmp\(kind, "weather"\)\))'
}
$temporary = Join-Path ([IO.Path]::GetTempPath()) ('goopad-refresh-policy-' + [guid]::NewGuid())
New-Item -ItemType Directory -Path $temporary | Out-Null
try {
    foreach ($entry in $patterns.GetEnumerator()) {
        $match = [regex]::Match($worker, $entry.Value)
        if (-not $match.Success) { throw "Missing actual worker block: $($entry.Key)" }
        Set-Content (Join-Path $temporary ($entry.Key + '.inc')) $match.Value -Encoding utf8
    }
    $json = Join-Path $root 'managed_components\espressif__cjson\cJSON'
    $executable = Join-Path $temporary 'test.exe'
    & zig cc -std=c11 -Wall -Wextra -Werror -I $temporary -I (Join-Path $root 'main') -I $json `
        (Join-Path $PSScriptRoot 'test_refresh_policy.c') (Join-Path $json 'cJSON.c') -o $executable
    if ($LASTEXITCODE -ne 0) { throw 'Refresh policy compilation failed' }
    & $executable
    if ($LASTEXITCODE -ne 0) { throw 'Refresh policy regression failed' }
} finally {
    Remove-Item -LiteralPath $temporary -Recurse -Force
}
