#!/usr/bin/env bash
cd "$(dirname "$0")/.." || exit 2

pause=no
[ "$1" = "--pause" ] && pause=yes

step() {
    if [ "$pause" = yes ] && [ "$1" -gt 1 ]; then
        printf '\nPress Enter for the next step'
        read -r _
    fi
    printf '\n=== Step %s: %s ===\n' "$1" "$2"
}

shown() {
    echo "> $*"
    "$@" 2>&1
    code=$?
    echo "(exit code $code)"
    return $code
}

COMPILER=./compiler
EXE=demo/demo
[ -f ./compiler.exe ] && COMPILER=./compiler.exe

echo "Mini language compiler - Group 19 - Phase 5 final demo"
echo "Date: $(date '+%Y-%m-%d %H:%M')    gcc: $(gcc --version | head -1)"

step 1 "Build the compiler from source"
MAKE_CMD=make
command -v make > /dev/null 2>&1 || MAKE_CMD=mingw32-make
echo "> $MAKE_CMD"
if ! "$MAKE_CMD" > /dev/null 2>&1; then
    echo "$MAKE_CMD failed"
    exit 1
fi
COMPILER=./compiler
[ -f ./compiler.exe ] && COMPILER=./compiler.exe
echo "Build OK: scanner, parser, compiler"

step 2 "The sample program (demo/demo.mini)"
cat demo/demo.mini

step 3 "Front end: scan, parse, check types, generate intermediate code"
echo "> $COMPILER demo/demo.mini"
"$COMPILER" demo/demo.mini 2>&1 | tail -1

step 4 "Optimizer report"
echo "> $COMPILER -O demo/demo.mini"
"$COMPILER" -O demo/demo.mini 2>&1 | grep -E '^(Optimizer|RESULT)'

step 5 "Run the program in the compiler's interpreter"
shown "$COMPILER" --run demo/demo.mini

step 6 "Compile to x86-64 and build a native executable (optimized)"
shown "$COMPILER" --build -O demo/demo.mini -o "$EXE"

step 7 "Run the native executable"
[ -f "$EXE.exe" ] && EXE="$EXE.exe"
shown "./$EXE"
code=$?

echo
if [ "$code" -eq 0 ]; then
    echo "Demo finished: the compiler built and ran demo.mini successfully."
else
    echo "Demo failed (exit code $code)."
fi
exit "$code"
