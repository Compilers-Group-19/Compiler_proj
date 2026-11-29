#OWNER: PS/CSC/23/0213
# Runs the scanner, the parser and (once Phase 3 is complete) the compiler on
# the test programs and checks the exit code and output of each run.
# Build first with .\build.ps1, then run:
#   .\tests\run_tests.ps1

$root    = Split-Path $PSScriptRoot -Parent
$scanner = Join-Path $root "scanner.exe"
$parser  = Join-Path $root "parser.exe"

if (-not (Test-Path $scanner) -or -not (Test-Path $parser)) {
    Write-Host "scanner.exe / parser.exe not found. Run .\build.ps1 first." -ForegroundColor Red
    exit 2
}

$script:failures = 0

function Check($exe, $file, $expectedCode, $expectedText) {
    $path  = Join-Path $PSScriptRoot $file
    $out   = & $exe $path | Out-String
    $code  = $LASTEXITCODE
    $label = (Split-Path $exe -Leaf) + " " + $file
    if ($code -eq $expectedCode -and $out.Contains($expectedText)) {
        Write-Host "PASS  $label" -ForegroundColor Green
    } else {
        Write-Host "FAIL  $label (exit code $code, expected $expectedCode, looking for: $expectedText)" -ForegroundColor Red
        $script:failures++
    }
}

# program    file                exit code   text that must appear in the output
Check $scanner "sample.mini"       0         "82 tokens, 0 lexical error(s)"
Check $scanner "errors.mini"       1         "25 tokens, 5 lexical error(s)"
Check $parser  "sample.mini"       0         "RESULT: SUCCESS"
Check $parser  "parse_ok.mini"     0         "RESULT: SUCCESS"
Check $parser  "parse_errors.mini" 1         "8 syntax error(s)"
Check $parser  "parse_recovery.mini" 1       "2 syntax error(s)"
Check $parser  "parse_edge_ok.mini" 0        "Int -9223372036854775808"
Check $parser  "too_deep.mini"     1         "nested too deeply"
Check $parser  "errors.mini"       1         "5 lexical error(s)"

# ---- Phase 3: the compiler (only built once every Phase 3 part is pushed)
$compiler = Join-Path $root "compiler.exe"

# Runs tests\run_<name>.mini (input from run_<name>.input if it exists) and
# compares what it prints with run_<name>.expected.
function CheckRun($name, $expectedCode) {
    $path      = Join-Path $PSScriptRoot "run_$name.mini"
    $inputFile = Join-Path $PSScriptRoot "run_$name.input"
    if (Test-Path $inputFile) {
        $out = Get-Content $inputFile | & $compiler --run $path | Out-String
    } else {
        $out = & $compiler --run $path | Out-String
    }
    $code     = $LASTEXITCODE
    $actual   = ($out -replace "`r", "").TrimEnd("`n")
    $expected = ((Get-Content -Raw (Join-Path $PSScriptRoot "run_$name.expected")) -replace "`r", "").TrimEnd("`n")
    $label    = "compiler.exe --run run_$name.mini"
    if ($code -eq $expectedCode -and $actual -eq $expected) {
        Write-Host "PASS  $label" -ForegroundColor Green
    } else {
        Write-Host "FAIL  $label (exit code $code, expected $expectedCode)" -ForegroundColor Red
        Write-Host "---- expected:`n$expected`n---- got:`n$actual" -ForegroundColor Red
        $script:failures++
    }
}

if (Test-Path $compiler) {
    Check $compiler "sample.mini"       0 "RESULT: SUCCESS"
    Check $compiler "sem_errors.mini"   1 "35 semantic error(s)"
    Check $compiler "parse_errors.mini" 1 "8 syntax error(s)"
    Check $compiler "errors.mini"       1 "5 lexical error(s)"
    CheckRun "basics"      0
    CheckRun "control"     0
    CheckRun "functions"   0
    CheckRun "arrays"      0
    CheckRun "read"        0
    CheckRun "index_error" 3
    CheckRun "overflow"    3
} else {
    Write-Host "SKIP  compiler tests (compiler.exe is built once every Phase 3 part is pushed)" -ForegroundColor Yellow
}

if ($script:failures -eq 0) {
    Write-Host "All tests passed." -ForegroundColor Green
} else {
    Write-Host "$($script:failures) test(s) failed." -ForegroundColor Red
}
exit $script:failures
