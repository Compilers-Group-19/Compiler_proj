# Phase 4: Code generation

The code generator turns the intermediate code (see `IR.md`) into x86-64
assembly in GNU (AT&T) syntax. gcc then assembles it and links it with a small
runtime library written in C, which gives a normal executable.

```
source --> scanner --> parser --> semantic analysis --> IR --> code generator --> .s
                                                                                   |
                                                       runtime (C) --> gcc --> executable
```

## Using it

```
compiler -S program.mini                 writes program.s (assembly for this computer)
compiler -S --target linux program.mini  assembly for Linux (or --target windows)
compiler --build program.mini            writes program.exe (Windows) or program (Linux)
compiler --build program.mini -o demo    choose the output name
```

`--build` needs gcc on the PATH (the same MinGW / GCC that builds the compiler).
Another C compiler can be chosen with the `MINI_CC` environment variable.

Exit codes of the compiler: 0 = success, 1 = errors in the program, 2 = file or
usage error, 4 = gcc failed. A compiled program exits with 0, or 3 after a
runtime error.

A compiled program prints exactly what `compiler --run` prints for the same
input, including runtime error messages. The tests check this for every
`tests/run_*.mini` program.

## Targets

| | Windows (x64) | Linux (x86-64) |
|---|---|---|
| Runtime call arguments | `rcx rdx r8 r9` | `rdi rsi rdx rcx` |
| 32 bytes reserved below each frame for runtime calls | yes | yes (unused) |
| Extra directive | | `.note.GNU-stack` |
| Executable | `name.exe`, linked with `-static` | `name`, linked with `-pthread` |

Everything else is the same for both targets.

## Values

Every value is 8 bytes:

| Type | Representation |
|---|---|
| int | 64-bit two's complement; `+ - *` wrap around like the interpreter |
| float | IEEE 754 double (the bits are moved through `rax` and `xmm0`/`xmm1`) |
| bool | 0 or 1 |
| string | pointer to `[8-byte length][bytes]`; the null pointer is the empty string |

String literals are stored once each in the data section. Strings may contain
any byte, including `\0`.

## Storage

- Global variables and global arrays: `.bss`, named `mini_g_<name>`, zero-filled.
- Locals and temporaries: one 8-byte slot each below `rbp`. Local arrays are a
  block of slots. An `array` instruction fills the array with zeros, every time
  it runs (so an array declared in a loop starts empty on every pass).
- Parameters: above the return address, at `16(%rbp)`, `24(%rbp)`, ...

Stack frame of a function:

```
        | argument 2      |  32(%rbp)
        | argument 1      |  24(%rbp)
        | argument 0      |  16(%rbp)
        | return address  |   8(%rbp)
rbp --> | saved rbp       |   0(%rbp)
        | locals, temps   |  -8(%rbp) ...
        | local arrays    |
        | 32 bytes        |  space for runtime calls
rsp --> +-----------------+  (16-byte aligned)
```

Frames larger than 4096 bytes are touched one page at a time while they are
created, so Windows can grow the stack.

## Functions

Functions are named `mini_f_<name>`; the top-level code becomes `mini_main`,
which the runtime calls.

A call stores the arguments in a 16-byte aligned area at the bottom of the
caller's stack, calls the function and removes the area again. The result
comes back in `rax`. Only `rax`, `rcx`, `rdx` and `xmm0`-`xmm2` are used inside a
function, plus the argument registers when calling the runtime, so nothing
has to be saved.

Like the interpreter, the generated code counts nested calls (`mini_depth`).
A call made while 100000 calls are already active (counting the top-level code)
stops the program with the stack overflow message.
The runtime runs the program on a thread with a 256 MB stack, so that limit is
reached before the real stack runs out.

## Instructions

| IR | Code |
|---|---|
| `x = y` | `movq` through `rax` |
| `+ - *` (int) | `addq`, `subq`, `imulq` |
| `/ %` (int) | division by zero check, `x / -1` and `x % -1` handled separately (no overflow trap), otherwise `cqto` + `idivq` |
| `+ - * /` (float) | `addsd`, `subsd`, `mulsd`, `divsd`; `/` checks for zero first |
| `< <= > >= == !=` (int, bool) | `cmpq` + `setcc` |
| comparisons (float) | `ucomisd` + `seta`/`setae`/`sete`; false whenever a NaN is involved, like C++ |
| `==` `!=` (string) | runtime `mini_str_eq` (length + bytes) |
| `-x` | `negq` (int), flip the sign bit (float) |
| `!x` | `xorq $1` |
| `(float) x` | `cvtsi2sdq` |
| `goto`, `if`, `ifFalse` | `jmp`, `testq` + `jne`/`je` |
| `a[i]`, `a[i] = x` | unsigned compare of `i` with the size, then `(base, i, 8)` addressing |
| `print`, `read` | runtime calls |

## Runtime

The runtime is C source kept inside the compiler (`src/codegen/runtime_source.cpp`).
`--build` writes it next to the output for gcc and deletes it afterwards.

| Function | Job |
|---|---|
| `mini_print_int`, `mini_print_float`, `mini_print_bool`, `mini_print_string`, `mini_println` | output, formatted like the interpreter (floats with `%g`, `.0` added to whole numbers) |
| `mini_read_int`, `mini_read_float`, `mini_read_bool`, `mini_read_string` | read one whitespace-separated word; the same errors as the interpreter |
| `mini_str_eq` | string equality |
| `mini_error_div_zero`, `mini_error_index`, `mini_error_overflow`, `mini_error_no_return` | print `Runtime error at line N: ...` and exit with code 3 |
| `main` | starts `mini_main` on a thread with a large stack |

## Source files

| File | Contents |
|---|---|
| `src/codegen/target.h`, `target.cpp` | Windows / Linux differences |
| `src/codegen/asm_writer.h`, `asm_writer.cpp` | writing assembly text, string literals |
| `src/codegen/frame.h`, `frame.cpp` | stack frame layout |
| `src/codegen/codegen.h`, `codegen_program.cpp` | the generator class, functions, prologue and epilogue, globals |
| `src/codegen/codegen_values.cpp` | loading and storing values, runtime calls, copy, unary, conversion |
| `src/codegen/codegen_arith.cpp` | binary operators and comparisons |
| `src/codegen/codegen_flow.cpp` | jumps, print, read |
| `src/codegen/codegen_calls.cpp` | calls, return, arrays |
| `src/codegen/runtime.h`, `runtime_source.cpp` | the runtime library |
| `src/codegen/builder.h`, `builder.cpp` | running gcc |

## Example

`func int sq(int n) { return n * n; }` becomes

```
mini_f_sq:
    pushq %rbp
    movq %rsp, %rbp
    subq $48, %rsp
    movq 16(%rbp), %rax
    movq 16(%rbp), %rcx
    imulq %rcx, %rax
    movq %rax, -8(%rbp)
    movq -8(%rbp), %rax
    movq %rbp, %rsp
    popq %rbp
    ret
```

The code is straightforward on purpose: every value goes through memory.
Phase 5 (the optimizer) can improve it.
