# Owner: PS/CSC/23/0213
#!/usr/bin/env bash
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

COMPILER=./compiler
[ -f ./compiler.exe ] && COMPILER=./compiler.exe

WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT

compare_output() {
    label="$1"; file="$2"; code="$3"; want="$4"; name="$5"
    out=$(tr -d '\r' < "$file")
    expected=$(tr -d '\r' < "tests/run_$name.expected")
    if [ "$code" -eq "$want" ] && [ "$out" = "$expected" ]; then
        echo "PASS  $label"
    else
        echo "FAIL  $label (exit code $code, expected $want)"
        diff <(printf '%s\n' "$expected") <(printf '%s\n' "$out") | head -20
        failures=$((failures + 1))
    fi
}

run_and_build() {
    name="$1"; want="$2"; flag="$3"; input="$4"
    "$COMPILER" --run $flag "tests/run_$name.mini" < "$input" > "$WORK/out" 2>&1
    code=$?
    compare_output "$(basename "$COMPILER") --run${flag:+ $flag} run_$name.mini" "$WORK/out" "$code" "$want" "$name"

    [ "$CODEGEN" = yes ] || return
    exe="$WORK/run_$name"
    rm -f "$exe" "$exe.exe"
    if ! "$COMPILER" --build $flag "tests/run_$name.mini" -o "$exe" > "$WORK/build" 2>&1; then
        echo "FAIL  $(basename "$COMPILER") --build${flag:+ $flag} run_$name.mini (could not build)"
        head -20 "$WORK/build"
        failures=$((failures + 1))
        return
    fi
    [ -f "$exe.exe" ] && exe="$exe.exe"
    "$exe" < "$input" > "$WORK/out" 2>&1
    code=$?
    compare_output "native run_$name (built with --build${flag:+ $flag})" "$WORK/out" "$code" "$want" "$name"
}

check_run() {
    if [ ! -f "tests/run_$1.mini" ]; then
        echo "SKIP  run_$1.mini (not in the repository yet)"
        return
    fi
    input=/dev/null
    [ -f "tests/run_$1.input" ] && input="tests/run_$1.input"
    run_and_build "$1" "$2" "" "$input"
    [ "$OPT" = yes ] && run_and_build "$1" "$2" "-O" "$input"
}

if [ -f "$COMPILER" ]; then
    CODEGEN=no
    "$COMPILER" -S tests/sample.mini -o "$WORK/probe.s" > /dev/null 2>&1 && CODEGEN=yes
    OPT=no
    "$COMPILER" -O tests/sample.mini > /dev/null 2>&1 && OPT=yes
    check "$COMPILER" sample.mini       0 "RESULT: SUCCESS"
    check "$COMPILER" sem_errors.mini   1 "35 semantic error(s)"
    check "$COMPILER" parse_errors.mini 1 "8 syntax error(s)"
    check "$COMPILER" errors.mini       1 "5 lexical error(s)"
    [ "$CODEGEN" = yes ] || echo "SKIP  native builds (code generation is built in once every Phase 4 part is pushed)"
    if [ "$OPT" = yes ]; then
        out=$("$COMPILER" -O tests/sample.mini 2>&1)
        code=$?
        if [ "$code" -eq 0 ] && printf '%s' "$out" | grep -qF "Optimizer:"; then
            echo "PASS  $(basename "$COMPILER") -O sample.mini"
        else
            echo "FAIL  $(basename "$COMPILER") -O sample.mini (exit code $code, no optimizer report)"
            failures=$((failures + 1))
        fi
    else
        echo "SKIP  optimized runs (the optimizer is built in once every Phase 5 part is pushed)"
    fi
    check_run basics      0
    check_run control     0
    check_run functions   0
    check_run arrays      0
    check_run read        0
    check_run index_error 3
    check_run overflow    3
    check_run cg_math     0
    check_run cg_calls    0
    check_run cg_memory   0
    check_run div_zero    3
    check_run opt_fold    3
    check_run opt_flow    3
else
    echo "SKIP  compiler tests (compiler is built once every Phase 3 part is pushed)"
fi

if [ "$failures" -eq 0 ]; then
    echo "All tests passed."
else
    echo "$failures test(s) failed."
fi
exit "$failures"
