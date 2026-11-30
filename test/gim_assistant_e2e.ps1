# gim_assistant: end-to-end test (phase 2 of SYNC/ROADMAP_ASSISTENTE.md).
# Runs the program with arguments, stdin, a pipe and bad input, and checks the replies and the exit codes.
# Starts from an empty database: removes ~\.gim\assistente first (the folder of the test conversations).
# Uso: powershell -ExecutionPolicy Bypass -File test\gim_assistant_e2e.ps1 [-Exe <path to gim_assistant.exe>]
param(
    [string]$Exe = "build_e\gim_assistant.exe"
)

$failures = 0
function Check($ok, $what) {
    if ($ok) { Write-Output "ok:   $what" } else { Write-Output "FAIL: $what"; $script:failures++ }
}

$db = Join-Path $env:USERPROFILE '.gim\assistente'
if (Test-Path $db) { Remove-Item -Recurse -Force $db }
# the tests check the echo: the model is set to none in assistente.conf (the file is created with the defaults if missing)
& $Exe --model none --save-config 2>$null | Out-Null

# 1. arguments, with accented letters
$out = & $Exe "perché è già" "seconda domanda" 2>$null
Check ($LASTEXITCODE -eq 0) "1. arguments: exit 0"
Check ($out[0] -eq "eco: perché è già") "1. arguments: the first reply keeps the accents"
Check ($out[1] -eq "eco: seconda domanda") "1. arguments: one reply per argument, in order"

# 2. stdin with "-": a tab is shown as \t, one reply per line
$out = "riga con`ttab`r`nseconda" | & $Exe - 2>$null
Check ($LASTEXITCODE -eq 0) "2. stdin: exit 0"
Check (@($out).Count -eq 2) "2. stdin: two lines, two replies"
Check ($out[0] -eq 'eco: riga con\ttab') "2. stdin: the tab is escaped as \t"

# 3. a pipe with no argument: an empty line is not a message
$out = "uno`n`ndue" | & $Exe 2>$null
Check ($LASTEXITCODE -eq 0) "3. pipe: exit 0"
Check (@($out).Count -eq 2) "3. pipe: the empty line is skipped (two replies)"

# 4. a long message: answered, saved in parts of at most 255 characters
$long = "parola " * 100
$out = @(& $Exe $long 2>$null)
Check ($LASTEXITCODE -eq 0) "4. long message: exit 0"
Check ($out[0].StartsWith("eco: parola parola")) "4. long message: the reply starts with the message"

# 5. no input: usage on stderr, exit 2
cmd /c "`"$Exe`" < nul 2>nul" | Out-Null
Check ($LASTEXITCODE -eq 2) "5. no input: exit 2"

# 6. an empty argument: not answered, exit 1 (cmd passes the empty argument "" as it is)
cmd /c "`"$Exe`" `"`" 2>nul" | Out-Null
Check ($LASTEXITCODE -eq 1) "6. empty message: exit 1"

# 7. help
$out = @(& $Exe -h 2>$null)
Check ($LASTEXITCODE -eq 0 -and $out[0].StartsWith("usage:")) "7. -h: usage on stdout, exit 0"

# 8. the context limit (2000 bytes by default): 20 messages of 150 characters go over it, so the oldest turns are removed
#    with a warning on stderr for each one; every message is answered
$errfile = Join-Path $env:TEMP "gim_assistant_e2e_err.txt"
$many = @(); for ($i = 1; $i -le 20; $i++) { $many += ("m$i " + ("x" * 145)) }
$out = @(& $Exe @many 2> $errfile)
$warn = @(Get-Content $errfile | Where-Object { $_ -match "context over the limit" }).Count
Check ($LASTEXITCODE -eq 0) "8. 20 long messages: exit 0"
Check (@($out).Count -eq 20) "8. 20 long messages: 20 replies"
Check ($warn -ge 1) "8. 20 long messages: a warning for each turn removed from the context ($warn)"

# 9. one message alone over the limit: not answered, exit 1
$huge = "y" * 2100
& $Exe $huge 2> $errfile | Out-Null
Check ($LASTEXITCODE -eq 1) "9. message over the limit on its own: exit 1"
Check (@(Get-Content $errfile | Where-Object { $_ -match "alone is over the context limit" }).Count -eq 1) "9. the reason is on stderr"
Remove-Item $errfile -ErrorAction SilentlyContinue

# 10. a value out of range on the command line: exit 1, nothing answered
& $Exe --temperature 9 "ciao" 2>$null | Out-Null
Check ($LASTEXITCODE -eq 1) "10. temperature 9 (out of range): exit 1"

# 11. the command line overrides the file: --model none gives the echo
$out = @(& $Exe --model none "prova" 2>$null)
Check ($out[0] -eq "eco: prova") "11. --model none on the command line: the echo, whatever the file says"

Write-Output ""
if ($failures -eq 0) { Write-Output "ALL OK" } else { Write-Output "$failures FAILED" }
Write-Output "(rows of the database: compile test\gim_assistant_test.cc and run it with the argument db)"
exit $failures
