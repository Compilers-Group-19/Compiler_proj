#!/usr/bin/env bash
# owner: PS/CSC/23/0213
# Runs the scanner, the parser and (once Phase 3 is complete) the compiler on
# the test programs and checks the exit code and output of each run
# (Linux, macOS, Git Bash, MSYS2).
# Build first with `make` (or .\build.ps1 on Windows), then run:
#   bash tests/run_tests.sh

cd "$(dirname "$0")/.." || exit 2

# On Windows (Git Bash) the programs are called scanner.exe / parser.exe
SCANNER=./scanner
PARSER=./parser
[ -f ./scanner.exe ] && SCANNER=./scanner.exe
[ -f ./parser.exe ] && PARSER=./parser.exe

if [ ! -f "$SCANNER" ] || [ ! -f "$PARSER" ]; then
    echo "scanner / parser not found. Build first (make)."
    exit 2
fi

failures=0

# check <program> <file> <expected exit code> <text that must appear>
check() {
    out=$("$1" "tests/$2" 2>&1)
    code=$?
    if [ "$code" -eq "$3" ] && printf '%s' "$out" | grep -qF -- "$4"; then
        echo "PASS  $(basename "$1") $2"
    else
        echo "FAIL  $(basename "$1") $2 (exit code $code, expected $3, looking for: $4)"
        failures=$((failures + 1))
    fi
}

check "$SCANNER" sample.mini       0 "82 tokens, 0 lexical error(s)"
check "$SCANNER" errors.mini       1 "25 tokens, 5 lexical error(s)"
check "$PARSER"  sample.mini       0 "RESULT: SUCCESS"
check "$PARSER"  parse_ok.mini     0 "RESULT: SUCCESS"
check "$PARSER"  parse_errors.mini 1 "8 syntax error(s)"
check "$PARSER"  parse_recovery.mini 1 "2 syntax error(s)"
check "$PARSER"  parse_edge_ok.mini 0 "Int -9223372036854775808"
check "$PARSER"  too_deep.mini     1 "nested too deeply"
check "$PARSER"  errors.mini       1 "5 lexical error(s)"

# ---- Phase 3: the compiler (only built once every Phase 3 part is pushed)
COMPILER=./compiler
[ -f ./compiler.exe ] && COMPILER=./compiler.exe

# check_run <name> <expected exit code>
# Runs tests/run_<name>.mini (input from tests/run_<name>.input if it exists)
# and compares what it prints with tests/run_<name>.expected.
check_run() {
    input=/dev/null
    [ -f "tests/run_$1.input" ] && input="tests/run_$1.input"
    tmp=$(mktemp)
    "$COMPILER" --run "tests/run_$1.mini" < "$input" > "$tmp" 2>&1
    code=$?
    out=$(tr -d '\r' < "$tmp")
    rm -f "$tmp"
    expected=$(tr -d '\r' < "tests/run_$1.expected")
    if [ "$code" -eq "$2" ] && [ "$out" = "$expected" ]; then
        echo "PASS  $(basename "$COMPILER") --run run_$1.mini"
    else
        echo "FAIL  $(basename "$COMPILER") --run run_$1.mini (exit code $code, expected $2)"
        diff <(printf '%s\n' "$expected") <(printf '%s\n' "$out") | head -20
        failures=$((failures + 1))
    fi
}

if [ -f "$COMPILER" ]; then
    check "$COMPILER" sample.mini       0 "RESULT: SUCCESS"
    check "$COMPILER" sem_errors.mini   1 "35 semantic error(s)"
    check "$COMPILER" parse_errors.mini 1 "8 syntax error(s)"
    check "$COMPILER" errors.mini       1 "5 lexical error(s)"
    check_run basics      0
    check_run control     0
    check_run functions   0
    check_run arrays      0
    check_run read        0
    check_run index_error 3
    check_run overflow    3
else
    echo "SKIP  compiler tests (compiler is built once every Phase 3 part is pushed)"
fi

if [ "$failures" -eq 0 ]; then
    echo "All tests passed."
else
    echo "$failures test(s) failed."
fi
exit "$failures"
