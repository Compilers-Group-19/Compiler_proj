param(
    [switch]$Pause,
    [string]$Transcript = ""
)

$root = Split-Path $PSScriptRoot -Parent
Push-Location $root
$script:log = New-Object System.Collections.Generic.List[string]

function Say($text, $color = "Gray") {
    Write-Host $text -ForegroundColor $color
    $script:log.Add([string]$text)
}

function Step($number, $title) {
    if ($Pause -and $number -gt 1) { Read-Host "`nPress Enter for the next step" | Out-Null }
    Say ""
    Say "=== Step ${number}: $title ===" "Cyan"
}

function Invoke-Shown($exe, [string[]]$arguments) {
    Say ("> " + ((@($exe) + $arguments) -join " ")) "Yellow"
    & ".\$exe" @arguments 2>&1 | ForEach-Object { Say $_ }
    $code = $LASTEXITCODE
    Say "(exit code $code)" "DarkGray"
    return $code
}

try {
    Say "Mini language compiler - Group 19 - Phase 5 final demo" "Green"
    Say ("Date: " + (Get-Date -Format "yyyy-MM-dd HH:mm") + "    gcc: " + ((& gcc --version | Select-Object -First 1)))

    Step 1 "Build the compiler from source"
    Say "> .\build.ps1" "Yellow"
    & .\build.ps1 | Out-Null
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path ".\compiler.exe")) {
        Say "build.ps1 failed" "Red"
        exit 1
    }
    Say "Build OK: scanner.exe, parser.exe, compiler.exe"

    Step 2 "The sample program (demo\demo.mini)"
    Get-Content "demo\demo.mini" | ForEach-Object { Say $_ }

    Step 3 "Front end: scan, parse, check types, generate intermediate code"
    Say "> compiler.exe demo\demo.mini" "Yellow"
    $front = & .\compiler.exe "demo\demo.mini" 2>&1
    $front | Select-Object -Last 1 | ForEach-Object { Say $_ }

    Step 4 "Optimizer report"
    Say "> compiler.exe -O demo\demo.mini" "Yellow"
    & .\compiler.exe -O "demo\demo.mini" 2>&1 | Where-Object { $_ -match "^(Optimizer|RESULT)" } | ForEach-Object { Say $_ }

    Step 5 "Run the program in the compiler's interpreter"
    $null = Invoke-Shown "compiler.exe" @("--run", "demo\demo.mini")

    Step 6 "Compile to x86-64 and build a native executable (optimized)"
    $null = Invoke-Shown "compiler.exe" @("--build", "-O", "demo\demo.mini", "-o", "demo\demo.exe")

    Step 7 "Run the native executable"
    $code = Invoke-Shown "demo\demo.exe" @()

    Say ""
    if ($code -eq 0) { Say "Demo finished: the compiler built and ran demo.mini successfully." "Green" }
    else { Say "Demo failed (exit code $code)." "Red" }
} finally {
    if ($Transcript -ne "") { $script:log | Set-Content -Encoding utf8 $Transcript }
    Pop-Location
}
