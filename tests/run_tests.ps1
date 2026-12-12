# Owner: PS/CSC/23/0213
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

$compiler = Join-Path $root "compiler.exe"

$work = Join-Path ([System.IO.Path]::GetTempPath()) ("mini_tests_" + [System.Guid]::NewGuid().ToString("N"))
New-Item -ItemType Directory -Path $work | Out-Null
$script:codegen = $false

function Invoke-Program($exe, $arguments, $inputFile) {
    if (Test-Path $inputFile) {
        $out = Get-Content $inputFile | & $exe @arguments 2>&1 | Out-String
    } else {
        $out = & $exe @arguments 2>&1 | Out-String
    }
    return @{ Output = $out; Code = $LASTEXITCODE }
}

function Compare-Output($label, $result, $expectedCode, $name) {
    $actual   = ($result.Output -replace "`r", "").TrimEnd("`n")
    $expected = ((Get-Content -Raw (Join-Path $PSScriptRoot "run_$name.expected")) -replace "`r", "").TrimEnd("`n")
    if ($result.Code -eq $expectedCode -and $actual -eq $expected) {
        Write-Host "PASS  $label" -ForegroundColor Green
    } else {
        Write-Host "FAIL  $label (exit code $($result.Code), expected $expectedCode)" -ForegroundColor Red
        Write-Host "---- expected:`n$expected`n---- got:`n$actual" -ForegroundColor Red
        $script:failures++
    }
}

function RunAndBuild($name, $expectedCode, $flags, $inputFile) {
    $path  = Join-Path $PSScriptRoot "run_$name.mini"
    $shown = (@("") + $flags) -join " "
    $result = Invoke-Program $compiler (@("--run") + $flags + @($path)) $inputFile
    Compare-Output "compiler.exe --run$shown run_$name.mini" $result $expectedCode $name

    if (-not $script:codegen) { return }
    $exe = Join-Path $work "run_$name.exe"
    if (Test-Path $exe) { Remove-Item $exe }
    $build = & $compiler (@("--build") + $flags + @($path, "-o", $exe)) 2>&1 | Out-String
    if ($LASTEXITCODE -ne 0) {
        Write-Host "FAIL  compiler.exe --build$shown run_$name.mini (could not build)`n$build" -ForegroundColor Red
        $script:failures++
        return
    }
    $result = Invoke-Program $exe @() $inputFile
    Compare-Output "native run_$name.exe (built with --build$shown)" $result $expectedCode $name
}

function CheckRun($name, $expectedCode) {
    $path      = Join-Path $PSScriptRoot "run_$name.mini"
    $inputFile = Join-Path $PSScriptRoot "run_$name.input"
    if (-not (Test-Path $path)) {
        Write-Host "SKIP  run_$name.mini (not in the repository yet)" -ForegroundColor Yellow
        return
    }
    RunAndBuild $name $expectedCode @() $inputFile
    if ($script:optimizer) { RunAndBuild $name $expectedCode @("-O") $inputFile }
}

if (Test-Path $compiler) {
    & $compiler -S (Join-Path $PSScriptRoot "sample.mini") -o (Join-Path $work "probe.s") 2>&1 | Out-Null
    $script:codegen = ($LASTEXITCODE -eq 0)
    & $compiler -O (Join-Path $PSScriptRoot "sample.mini") 2>&1 | Out-Null
    $script:optimizer = ($LASTEXITCODE -eq 0)
    Check $compiler "sample.mini"       0 "RESULT: SUCCESS"
    Check $compiler "sem_errors.mini"   1 "35 semantic error(s)"
    Check $compiler "parse_errors.mini" 1 "8 syntax error(s)"
    Check $compiler "errors.mini"       1 "5 lexical error(s)"
    if (-not $script:codegen) {
        Write-Host "SKIP  native builds (code generation is built in once every Phase 4 part is pushed)" -ForegroundColor Yellow
    }
    if ($script:optimizer) {
        $out = & $compiler -O (Join-Path $PSScriptRoot "sample.mini") | Out-String
        if ($LASTEXITCODE -eq 0 -and $out.Contains("Optimizer:")) {
            Write-Host "PASS  compiler.exe -O sample.mini" -ForegroundColor Green
        } else {
            Write-Host "FAIL  compiler.exe -O sample.mini (no optimizer report)" -ForegroundColor Red
            $script:failures++
        }
    } else {
        Write-Host "SKIP  optimized runs (the optimizer is built in once every Phase 5 part is pushed)" -ForegroundColor Yellow
    }
    CheckRun "basics"      0
    CheckRun "control"     0
    CheckRun "functions"   0
    CheckRun "arrays"      0
    CheckRun "read"        0
    CheckRun "index_error" 3
    CheckRun "overflow"    3
    CheckRun "cg_math"     0
    CheckRun "cg_calls"    0
    CheckRun "cg_memory"   0
    CheckRun "div_zero"    3
    CheckRun "opt_fold"    3
    CheckRun "opt_flow"    3
    Remove-Item -Recurse -Force $work
} else {
    Write-Host "SKIP  compiler tests (compiler.exe is built once every Phase 3 part is pushed)" -ForegroundColor Yellow
}

if ($script:failures -eq 0) {
    Write-Host "All tests passed." -ForegroundColor Green
} else {
    Write-Host "$($script:failures) test(s) failed." -ForegroundColor Red
}
exit $script:failures
