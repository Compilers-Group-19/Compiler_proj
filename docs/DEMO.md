# Final demo

The Phase 5 submission has to show that our own finished compiler compiles and runs a
simple program written in the class mini language. This page is that evidence.

| Evidence | Where |
|----------|-------|
| Sample program | [`demo/demo.mini`](../demo/demo.mini) |
| Demo script | [`demo/run_demo.ps1`](../demo/run_demo.ps1) (Windows), [`demo/run_demo.sh`](../demo/run_demo.sh) (Linux, macOS, Git Bash) |
| Terminal transcript | [`demo/transcript.txt`](../demo/transcript.txt), also copied below |
| Screenshots | [`docs/demo/screenshot_front_end.png`](demo/screenshot_front_end.png), [`docs/demo/screenshot_run.png`](demo/screenshot_run.png) |
| Recording | [`docs/demo/recording.mp4`](demo/recording.mp4), 2 min 34 s |

## The sample program

`demo/demo.mini` uses most of the language: global array, functions with parameters and
return values, recursion (`factorial`), `while` and `for` loops, `if`, int, float, bool and
string values, `%`, comparisons, `&&`, and mixed int/float arithmetic. It needs no input.

It prints the greatest common divisor of 84 and 36, 10!, the first ten primes, a grade for
six scores, and the total, best and average score.

## Running the demo

From the project root:

```
.\demo\run_demo.ps1                 Windows PowerShell
bash demo/run_demo.sh               Linux, macOS, Git Bash
```

The script goes through seven steps:

1. build the scanner, parser and compiler from source (`build.ps1` or `make`);
2. print the sample program;
3. run the front end (scanner, parser, semantic analysis, intermediate code);
4. show the optimizer report (`compiler -O`);
5. run the program with the compiler's interpreter (`compiler --run`);
6. compile it to x86-64 assembly and build a native executable with the optimizer on
   (`compiler --build -O demo/demo.mini -o demo/demo.exe`);
7. run that executable.

Steps 5 and 7 must print exactly the same thing, and both must exit with code 0.

Options:

- `.\demo\run_demo.ps1 -Pause` (or `bash demo/run_demo.sh --pause`) waits for Enter between
  steps, which is easier to follow when presenting or recording;
- `.\demo\run_demo.ps1 -Transcript demo\transcript.txt` also saves everything it prints to a
  file. That is how the transcript below was made.

`make demo` runs the bash version.

## Screenshots

Steps 3 to 5 (front end, optimizer report, interpreter):

![Steps 3 to 5](demo/screenshot_front_end.png)

Steps 5 to 7 (interpreter, native build, native run):

![Steps 5 to 7](demo/screenshot_run.png)

## Recording

[`docs/demo/recording.mp4`](demo/recording.mp4) is a screen recording of
`.\demo\run_demo.ps1 -Pause` on Windows 11, going through all seven steps: building the
compiler, the program, the front end, the optimizer report, the interpreter run, the native
build and the native run.

To record it again: make the PowerShell window large, press **Win + Shift + R** (Snipping
Tool) and select the window, run `.\demo\run_demo.ps1 -Pause`, press Enter after each step,
then stop the recording. Keep the file under 25 MB so it can be uploaded through the GitHub
website.

## Transcript

Captured with `.\demo\run_demo.ps1 -Transcript demo\transcript.txt` on Windows 11 with
MinGW-w64 gcc 13.2.

```
Mini language compiler - Group 19 - Phase 5 final demo
Date: 2026-12-05 15:00    gcc: gcc.exe (MinGW-W64 x86_64-ucrt-posix-seh, built by Brecht Sanders, r8) 13.2.0

=== Step 1: Build the compiler from source ===
> .\build.ps1
Build OK: scanner.exe, parser.exe, compiler.exe

=== Step 2: The sample program (demo\demo.mini) ===
int scores[6];

func int gcd(int a, int b) {
    while (b != 0) {
        int r = a % b;
        a = b;
        b = r;
    }
    return a;
}

func bool isPrime(int n) {
    if (n < 2) return false;
    for (int d = 2; d * d <= n; d = d + 1) {
        if (n % d == 0) return false;
    }
    return true;
}

func int factorial(int n) {
    if (n <= 1) return 1;
    return n * factorial(n - 1);
}

func string grade(int score) {
    if (score >= 80) return "A";
    if (score >= 70) return "B";
    if (score >= 60) return "C";
    return "F";
}

print("Group 19 mini compiler - final demo");
print("-----------------------------------");

print("gcd(84, 36) = ", gcd(84, 36));
print("10! = ", factorial(10));

int found = 0;
int n = 2;
while (found < 10) {
    if (isPrime(n)) {
        print("prime #", found + 1, ": ", n);
        found = found + 1;
    }
    n = n + 1;
}

scores[0] = 91;
scores[1] = 78;
scores[2] = 64;
scores[3] = 55;
scores[4] = 83;
scores[5] = 70;

int total = 0;
int best = 0;
for (int i = 0; i < 6; i = i + 1) {
    total = total + scores[i];
    if (scores[i] > best) best = scores[i];
    print("student ", i + 1, ": ", scores[i], " -> ", grade(scores[i]));
}
float average = total / 6.0;
print("total = ", total, ", best = ", best, ", average = ", average);
print("class passed: ", average >= 60.0 && best > 90);
print("done");

=== Step 3: Front end: scan, parse, check types, generate intermediate code ===
> compiler.exe demo\demo.mini
RESULT: SUCCESS - no semantic errors, intermediate code generated (exit code 0)

=== Step 4: Optimizer report ===
> compiler.exe -O demo\demo.mini
Optimizer: 146 -> 138 instructions (0 folded, 4 propagated, 8 dead, 0 jump/label changes, 1 unused local(s), 2 round(s))
RESULT: SUCCESS - no semantic errors, intermediate code generated (exit code 0)

=== Step 5: Run the program in the compiler's interpreter ===
> compiler.exe --run demo\demo.mini
Group 19 mini compiler - final demo
-----------------------------------
gcd(84, 36) = 12
10! = 3628800
prime #1: 2
prime #2: 3
prime #3: 5
prime #4: 7
prime #5: 11
prime #6: 13
prime #7: 17
prime #8: 19
prime #9: 23
prime #10: 29
student 1: 91 -> A
student 2: 78 -> B
student 3: 64 -> C
student 4: 55 -> F
student 5: 83 -> A
student 6: 70 -> B
total = 441, best = 91, average = 73.5
class passed: true
done
(exit code 0)

=== Step 6: Compile to x86-64 and build a native executable (optimized) ===
> compiler.exe --build -O demo\demo.mini -o demo\demo.exe
RESULT: SUCCESS - executable written to demo\demo.exe (exit code 0)
(exit code 0)

=== Step 7: Run the native executable ===
> demo\demo.exe
Group 19 mini compiler - final demo
-----------------------------------
gcd(84, 36) = 12
10! = 3628800
prime #1: 2
prime #2: 3
prime #3: 5
prime #4: 7
prime #5: 11
prime #6: 13
prime #7: 17
prime #8: 19
prime #9: 23
prime #10: 29
student 1: 91 -> A
student 2: 78 -> B
student 3: 64 -> C
student 4: 55 -> F
student 5: 83 -> A
student 6: 70 -> B
total = 441, best = 91, average = 73.5
class passed: true
done
(exit code 0)

Demo finished: the compiler built and ran demo.mini successfully.
```
