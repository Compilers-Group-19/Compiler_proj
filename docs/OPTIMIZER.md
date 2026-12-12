# Phase 5: Optimizer

The optimizer works in two places:

1. on the **intermediate code**, after semantic analysis and before the program is run or
   compiled (`src/opt/optimizer.cpp`, `opt_*.cpp`);
2. on the **assembly text**, after code generation (`src/opt/peephole.cpp`).

```
source --> scanner --> parser --> semantic --> IR --> [IR optimizer] --> codegen --> [peephole] --> gcc
```

It is switched on with `-O`, which works with every mode of the compiler:

```
compiler -O program.mini              optimized intermediate code + a report
compiler --run -O program.mini        run the optimized program
compiler -S -O program.mini           optimized assembly + a report
compiler --build -O program.mini      optimized executable
```

The report looks like this:

```
Optimizer: 15 -> 6 instructions (2 folded, 3 propagated, 5 dead, 5 jump/label changes, 2 unused local(s), 3 round(s))
Peephole: 2 assembly line(s) removed or simplified
```

## Example

```
func int area(int w) {
    int h = 2 * 3;
    int unused = w * 100;
    if (false) print("never");
    return w * h + 0;
}
```

| Without `-O` | With `-O` |
|--------------|-----------|
| <pre>func area(w: int) -> int<br>  local h: int<br>  local unused: int<br>  t1:int = 2 * 3<br>  h = t1<br>  t2:int = w * 100<br>  unused = t2<br>  ifFalse false goto L1<br>  print "never"<br>  println<br>L1:<br>  t3:int = w * h<br>  t4:int = t3 + 0<br>  return t4<br>end area</pre> | <pre>func area(w: int) -> int<br>  t3:int = w * 6<br>  return t3<br>end area</pre> |

The x86-64 code for `area` goes from 31 lines to 10:

```
mini_f_area:
    pushq %rbp
    movq %rsp, %rbp
    subq $48, %rsp
    movq 16(%rbp), %rax
    movq $6, %rcx
    imulq %rcx, %rax
    movq %rax, -8(%rbp)
    movq %rbp, %rsp
    popq %rbp
    ret
```

## The IR passes

`Optimizer::run()` optimizes each function (and the top-level code) on its own. The four
passes below run one after another, in rounds, until a round changes nothing (at most 20
rounds). Each pass makes work for the others: folding creates copies, propagation turns
conditions into constants, jump simplification removes code, and removed code leaves
assignments that nobody reads.

### 1. Constant folding (`opt_fold.cpp`)

An operation whose operands are all constants is computed at compile time and becomes a
copy: `t1 = 2 * 3` becomes `t1 = 6`. Folding follows the exact rules of the interpreter
and of the generated code:

- `int` `+ - *` wrap around on overflow (`9223372036854775807 + 1` is the smallest int);
- `x / -1` is `-x` (wrapping) and `x % -1` is `0`;
- `/` and `%` by `0` are **never** folded, so the program still stops with
  "division by zero" at the right line; the same holds for float division by `0.0`;
- comparisons of ints, floats, bools and strings, `!`, unary `-` and int-to-float
  conversion are folded too.

It also applies a few safe int identities: `x + 0`, `0 + x`, `x - 0`, `x * 1`, `1 * x`,
`x / 1` become `x`; `x * 0`, `0 * x`, `x - x`, `x % 1`, `x % -1` become `0`. These are only
used for ints: `x * 0.0` is not `0.0` when `x` is negative or infinite.

### 2. Constant and copy propagation (`opt_propagate.cpp`)

After `h = 6`, later uses of `h` are replaced by `6`; after `b = a`, later uses of `b` are
replaced by `a`. This is done inside a basic block (code between two labels), so it is
always correct whatever path the program took:

- every label ends the block and forgets everything;
- assigning a variable forgets what was known about it and every copy of it;
- a function call forgets everything about global variables, because the function may
  change them.

### 3. Dead code (`opt_dead.cpp`)

- An assignment to a temporary or local variable that is never read is removed
  (`unused = w * 100` above). Global variables are kept because functions can read them.
- Instructions that can fail at run time are always kept: division by something that is
  not a nonzero constant, array reads and writes (index check), `read`, and calls. For a
  call whose result is unused, only the result is dropped.
- `t3 = w * h` followed by `y = t3`, where `t3` is used only there, becomes `y = w * h`.
- `x = x` is removed.
- Local variables that no instruction mentions any more are removed from the function, so
  its stack frame gets smaller.

### 4. Jumps (`opt_jumps.cpp`)

- `ifFalse false goto L` becomes `goto L`; `ifFalse true goto L` is removed (and the same
  for `ifTrue`).
- A jump to a label that only jumps further is sent straight to the final label.
- Code after `goto` or `return` up to the next label can never run and is removed.
- A jump to the label right after it is removed.
- Labels that nothing jumps to are removed, which also joins basic blocks so
  propagation can see further.

If optimizing changes the line of a function's last instruction, a label carrying the
original line is added at the end, so the "ended without returning a value" error still
reports the same line.

## The peephole pass

The code generator keeps every value in memory, so its output often stores `rax` and then
loads it straight back. `peephole()` reads the assembly line by line and:

- removes `movq M, %rax` right after `movq %rax, M`;
- turns `movq M, %rcx` (or any general register) right after `movq %rax, M` into
  `movq %rax, %rcx`;
- removes `jmp L` when `L:` is the next line.

It only looks at neighbouring lines with no label in between, so no other code can jump in
between them.

## How it is tested

Every `tests/run_*.mini` program is run four ways: `--run`, `--run -O`, `--build`, and
`--build -O`. All four must print exactly the same text as `tests/run_*.expected` (which
comes from the unoptimized interpreter) and give the same exit code. Two test programs
target the optimizer:

| Test | What it checks |
|------|----------------|
| `run_opt_fold.mini` | folding with wrap-around, `-1` and zero divisors, float edge cases (`-0.0`, `0.1 + 0.2`), copy chains, loops, globals changed inside a call, a division whose result is unused still failing |
| `run_opt_flow.mini` | `if (true)`, `if (false)`, `while (false)`, code after `return`, nested loops, `&&`/`||` results, recursion deeper than the call limit |

## Files

| File | Contents |
|------|----------|
| `src/opt/optimizer.h`, `optimizer.cpp` | `Optimizer`, `OptStats`, the rounds, helpers shared by the passes |
| `src/opt/opt_fold.cpp` | constant folding and int identities |
| `src/opt/opt_propagate.cpp` | constant and copy propagation |
| `src/opt/opt_dead.cpp` | dead code and temporary copies |
| `src/opt/opt_jumps.cpp` | constant conditions, jump threading, unreachable code, labels |
| `src/opt/peephole.h`, `peephole.cpp` | the assembly peephole pass |

The optimizer is built into `compiler` once all eight files are present (the Makefile and
`build.ps1` add `-DMINI_OPT`). Without them, `-O` prints an error and everything else works
as before.
