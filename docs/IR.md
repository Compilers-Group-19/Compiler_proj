<!-- Owner: PS/CSC/23/0208  (Phase 3, Part 6) -->
# Phase 3b: Intermediate representation (IR)

After semantic analysis succeeds, the program is translated into
**three-address code**: per function, a flat list of simple instructions,
each with at most one operator. Expressions are broken into steps that use
temporaries (`t1`, `t2`, ...), and `if`/`while`/`for` become labels and
jumps. Phase 4 (code generation) translates this IR into target code, and
Phase 5 (the optimizer) improves it.

```
.\compiler.exe tests\sample.mini          print the IR
.\compiler.exe --run tests\sample.mini    run the IR (prints only the program's output)
```

## Example

```
func int fact(int n) {                    func fact(n: int) -> int
    if (n <= 1) return 1;                   t1:bool = n <= 1
    return n * fact(n - 1);                 ifFalse t1 goto L1
}                                           return 1
                                          L1:
                                            t2:int = n - 1
                                            param t2
                                            t3:int = call fact, 1
                                            t4:int = n * t3
                                            return t4
                                          end fact
```

## Program layout

```
global @count: int          global variables (also arrays: global @data: int[8])

func name(p: int, q: float) -> int
  local x: int              every local variable of the function
  local a: int[10]
  ...instructions...
end name

main                        the top-level statements, run from top to bottom
  ...instructions...
end main
```

## Operands

| Form | Meaning |
|------|---------|
| `t3` | temporary made by the compiler; where it gets a value it shows its type, `t3:int` |
| `x`, `x.1` | local variable or parameter (`x.1` is a second, shadowing `x` in the same function) |
| `@count` | global variable |
| `42`, `3.5`, `true`, `"text"` | constants |

## Instructions

| Instruction | Meaning |
|-------------|---------|
| `L1:` | label |
| `x = a` | copy |
| `t1:int = a + b` | binary operator: `+ - * / % == != < <= > >=` |
| `t1:int = -a`, `t1:bool = !a` | unary operator |
| `t1:float = (float) a` | int to float conversion |
| `goto L1` | jump |
| `ifFalse a goto L1` / `if a goto L1` | conditional jump |
| `param a` | pass one argument (in order) before a call |
| `t1:int = call f, 2` / `call f, 2` | call `f` with the last 2 params (with or without a result) |
| `return` / `return a` | return from a function |
| `array a[10]: int` | create an array, every element 0 |
| `t1:int = a[i]` | read an array element |
| `a[i] = v` | write an array element |
| `print a` | print one value (no newline) |
| `println` | newline (ends every print statement) |
| `read x` | read one value from the input into `x` |

## Translation rules

- **Operators:** `&&` and `||` short-circuit: the right side is only
  evaluated when needed:

  ```
  a && b                     a || b
    t1:bool = a                t1:bool = a
    ifFalse t1 goto L1         if t1 goto L1
    t1:bool = b                t1:bool = b
  L1:                        L1:
  ```
- **Conversions:** an int is converted to float, with an explicit
  `(float)` instruction, wherever a float is expected: `int + float`,
  assigning an int to a float, an int argument for a float parameter, an
  int returned from a float function. An int *constant* is converted
  directly (`2` becomes `2.0`).
- **Order:** expressions are evaluated left to right. If a variable is read
  and code to its right can change it (`x + f()` when `f` changes the global
  `x`, or `x + (x = 5)`), its value is copied into a temporary first.
- **Declarations:** `int x;` sets `x = 0` (`0.0`, `false`, `""` for the
  other types) every time it runs. `int a[5];` becomes `array a[5]: int`.
- **Control flow:**

  ```
  if (c) A else B      while (c) A            for (I; c; U) A
    t = c              L1:                      I
    ifFalse t goto L1    t = c                L1:
    A                    ifFalse t goto L2      t = c
    goto L2              A                      ifFalse t goto L2
  L1:                    goto L1                A
    B                  L2:                      U
  L2:                                           goto L1
                                              L2:
  ```
- **Calls:** all arguments are evaluated first, then passed with `param`,
  then `call`. A void function gets a `return` at its end if it has none.

## Running the IR (`src/ir/ir_interpreter.*`)

`compiler --run` executes the IR directly. This is how Phase 3 is tested:
the `tests/run_*.mini` programs must print exactly `tests/run_*.expected`.
Later phases can use it the same way (an optimized program must print the
same thing).

- `print` writes ints as `42`, floats as `3.5` / `1.0` (6 significant
  digits), bools as `true`/`false`, strings as they are.
- `read` reads one whitespace-separated word and converts it to the target's type.
- int arithmetic wraps around on overflow; `/` and `%` round toward zero.
- **Runtime errors** stop the program with exit code 3:
  `Runtime error at line 6: array index 3 is out of range for 'a' (size 3)`,
  `division by zero`, `read: no more input`, `read: expected int, got 'abc'`,
  and `stack overflow` after 100000 nested calls. Calls use an explicit
  stack, not C++ recursion, so deep recursion can not crash the compiler.

## Source files (`src/ir/`, `src/driver/`)

| File | Part | Contents |
|------|------|----------|
| `ir/ir.h`, `ir/ir_printer.cpp` | 6 | IR data structures and their text form |
| `ir/ir_gen.h`, `ir/ir_gen_stmts.cpp` | 7 | generator: functions, declarations, statements |
| `ir/ir_gen_exprs.cpp` | 8 | generator: expressions, conversions, calls |
| `ir/ir_interpreter.h`, `ir/ir_interpreter.cpp` | 9 | runs the IR |
| `driver/main_compiler.cpp` | 10 | the `compiler` program |
