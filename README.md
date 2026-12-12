# Mini Compiler (C++)

Term project: a compiler for the class mini language, built in five phases.
It compiles a mini program all the way to an optimized native x86-64 executable
(Windows or Linux):

```
source --> scanner --> parser --> semantic analysis --> IR --> optimizer --> x86-64 assembly --> peephole --> gcc --> executable
          (Phase 1)   (Phase 2)        (Phase 3)       (3)     (Phase 5)       (Phase 4)         (Phase 5)
```

**Final demo:** [`docs/DEMO.md`](docs/DEMO.md) has the sample program, the demo script, a
terminal transcript, screenshots and a screen recording of our compiler building and running it.

Group repository: COMPILER_GROUP_19

| Phase | Deliverable | Due | Status |
|-------|-------------|-----|--------|
| 1 | Scanner | 25 Oct 2026 | Done |
| 2 | Parser | 8 Nov 2026 | Done |
| 3 | Semantic analysis / IR | 22 Nov 2026 | Done |
| 4 | Code generation | 6 Dec 2026 | Done |
| 5 | Optimizer + final demo | 13 Dec 2026 | Done |

## Team Members
|GitHub Name | Index Numbers|
|------------|--------------|
|Isaac20_7| PS/CSC/23/0207|
|kweinor| PS/CSC/23/0211|
|oteng-codes| PS/CSC/23/0208|
|koffyed| PS/CSC/23/0212|
|iconzym65| PS/CSC/23/0213|
|KhofiBoysty| PS/CSC/23/0206|
|Frimpong304| PS/CSC/23/0210|
|gyampo1| PS/CSC/23/0215|
|Reindolff| PS/CSC/23/0209|
|Kelvin Ansah Larbi| PS/CSC/23/0214|

## Build and run

Requires g++ with C++17 support (gcc is also used by `compiler --build`). Three programs are built:
- `scanner` (Phase 1): prints the tokens
- `parser` (Phase 2): scanner + parser, prints the syntax tree
- `compiler` (Phases 3, 4 and 5): the whole compiler

| Command | Result |
|---------|--------|
| `compiler --build prog.mini` | native executable `prog.exe` (Windows) or `prog` (Linux) |
| `compiler -S prog.mini` | the x86-64 assembly, `prog.s` |
| `compiler --run prog.mini` | runs the program directly from the intermediate code |
| `compiler prog.mini` | prints the intermediate code |

Options: `-O` optimizes (with any of the commands above), `-o <file>` names the output,
`--target windows|linux` chooses the assembly target for `-S`.

Windows (PowerShell), from the project root:
```
.\build.ps1
.\scanner.exe tests\sample.mini      tokens
.\parser.exe tests\sample.mini       syntax tree
.\compiler.exe tests\sample.mini     intermediate code
.\compiler.exe --run tests\sample.mini   run the program
.\compiler.exe -S tests\sample.mini     x86-64 assembly (tests\sample.s)
.\compiler.exe --build tests\sample.mini   executable (tests\sample.exe)
.\compiler.exe --build -O tests\sample.mini   optimized executable
.\tests\run_tests.ps1                all tests
.\demo\run_demo.ps1                  the final demo
```
If PowerShell blocks scripts: `powershell -ExecutionPolicy Bypass -File .\build.ps1`

Linux / macOS / MSYS2:
```
make
./scanner tests/sample.mini
./parser tests/sample.mini
./compiler tests/sample.mini
./compiler --run tests/sample.mini
./compiler -S tests/sample.mini
./compiler --build tests/sample.mini
./compiler --build -O tests/sample.mini
make check
make demo
```

Running a program with no argument asks for a file path.
Exit code: 0 = success, 1 = lexical, syntax or semantic errors, 2 = file or usage error,
3 = runtime error (`compiler --run` and compiled programs), 4 = gcc could not build the executable.

Or compile directly with g++:
```
g++ -std=c++17 -Wall -Wextra -O2 -o scanner src/main.cpp src/scanner_*.cpp
g++ -std=c++17 -Wall -Wextra -O2 -o parser src/main_parser.cpp src/ast_printer.cpp src/parser_*.cpp src/scanner_*.cpp
g++ -std=c++17 -Wall -Wextra -O2 -DMINI_CODEGEN -DMINI_OPT -o compiler src/driver/*.cpp src/semantic/*.cpp src/ir/*.cpp src/codegen/*.cpp src/opt/*.cpp src/ast_printer.cpp src/parser_*.cpp src/scanner_*.cpp
```

## Repository layout

```
Makefile              build and test with make (Linux/macOS/MSYS2)
build.ps1             build on Windows PowerShell
docs/
  SCANNER.md          scanner design and token reference
  PARSER.md           parser design, grammar, AST and error handling
  SEMANTIC.md         semantic rules and error messages
  IR.md               the intermediate code and how it is run
  CODEGEN.md          x86-64 code generation and the runtime
  OPTIMIZER.md        the optimizer passes
  DEMO.md             the final demo: transcript, screenshots, recording
  demo/               screenshots (and the recording) of the demo
demo/
  demo.mini           the sample program for the final demo
  run_demo.ps1/.sh    builds the compiler and compiles and runs demo.mini step by step
  transcript.txt      output of a real run of the demo
src/                  Phase 1 and 2 sources (scanner, parser, AST, drivers)
  semantic/           Phase 3a: symbol table, type checking
  ir/                 Phase 3b: intermediate code, its generator and interpreter
  codegen/            Phase 4: x86-64 code generator, runtime, gcc driver
  opt/                Phase 5: IR optimizer and assembly peephole pass
  driver/             the compiler program
tests/                test programs and the scripts that run them
.github/workflows/    builds and runs the tests on every push
```

## Phase 1: Scanner

Files: `src/token.h` (token types), `src/scanner.h` and the scanner source files `src/scanner_*.cpp`, `src/main.cpp` (driver that prints tokens). Details: `docs/SCANNER.md`.

Each token records its type, lexeme, line and column.

**Token classes**
- Keywords: `int float bool string void if else while for return func print read true false`
- Identifiers: letter or `_`, followed by letters, digits or `_`
- Literals: integers (`42`), floats (`3.14`), strings (`"text"` with escapes `\n \t \r \0 \\ \"`)
- Operators: `+ - * / %`, `= == != < <= > >=`, `&& || !`
- Delimiters: `( ) { } [ ] , ; : .`
- Comments (skipped): `// line` and `/* block */`

**Error handling.** Lexical errors become `ERROR` tokens with a message and position, and scanning continues so several errors can be reported in one run. A UTF-8 byte order mark at the start of the file is skipped.

**Adapting to the class grammar.** Edit the keyword table in the scanner source and the token list in `src/token.h`.

## Phase 2: Parser

| File | Contents |
|------|----------|
| `src/ast.h` | AST node types |
| `src/ast_printer.h`, `src/ast_printer.cpp` | prints the tree as an indented outline |
| `src/parser.h` | `Parser` class and the full grammar (EBNF) |
| `src/parser_util.h` | small helpers shared by the parser files |
| `src/parser_core.cpp` | token helpers, error messages, error recovery |
| `src/parser_primary.cpp` | unary operators, calls, indexing, literals, parentheses |
| `src/parser_expressions.cpp` | assignment and the binary operators (by precedence) |
| `src/parser_statements.cpp` | statement dispatcher, variable declarations, blocks, expression statements |
| `src/parser_control.cpp` | `if`, `while`, `for`, `return`, `print`, `read` |
| `src/parser_program.cpp` | the whole program and function declarations |
| `src/main_parser.cpp` | driver for the `parser` program |

The parser takes the `std::vector<Token>` from `Scanner::scanTokens()` and returns a `std::unique_ptr<Program>`:

```cpp
Scanner scanner(source);
Parser parser(scanner.scanTokens());
auto program = parser.parse();
if (parser.errorCount() > 0) { /* parser.errors() holds the messages */ }
```

Grammar summary (the full EBNF is in `src/parser.h` and `docs/PARSER.md`):
- Program = functions and top-level statements in any order
- Statements: variable declaration (optionally an array `int a[5];`), block, `if/else`, `while`, `for`, `return`, `print(a, b)`, `read(x)`, expression statement
- Expressions, lowest to highest precedence: `=` (right-assoc), `||`, `&&`, `== !=`, `< <= > >=`, `+ -`, `* / %`, unary `! -`, calls / indexing / literals / parentheses

**Error handling.** Lexical errors stop the pipeline before parsing (they are listed first). Syntax errors use panic-mode recovery (skip to the next `;` or statement keyword; after an error in a function header the whole function is skipped), so several errors are reported in one run. Messages include line, column and the offending token. Nesting deeper than 200 levels is reported as an error instead of crashing.

**AST.** Every node carries `line` and `column`. Expressions and statements each have a `kind` enum, so the semantic phase can `switch` on `kind` and `static_cast` to the concrete node (see `src/ast_printer.cpp` for an example traversal).

**Arrays are one-dimensional:** `a[i]` is supported, `a[i][j]` and `f(x)[i]` are not.

**Not used by the grammar yet:** the `:` and `.` tokens. Add rules in `Parser::primary()` / `Parser::statement()` if the class spec requires them.

## Phase 3: Semantic analysis and intermediate code

`compiler` runs the scanner and parser, then:

1. **Semantic analysis** (`src/semantic/`, details in `docs/SEMANTIC.md`): scopes and a symbol
   table, declared-before-use, no duplicates in a scope, type checking with int to float
   widening, function calls (argument count and types), return values on every path,
   bool conditions, array rules (constant indexes are range-checked). All errors are
   reported in one run: `Semantic error at line 4, col 9: 'b' is not declared`.
2. **Intermediate code** (`src/ir/`, details in `docs/IR.md`): three-address code with
   temporaries, labels and jumps, short-circuit `&&`/`||`, explicit int to float conversions.
3. **IR interpreter** (`compiler --run`): runs the intermediate code, so every test program
   is checked by what it prints. Runtime errors (array index, division by zero, endless
   recursion) stop the program with a message and exit code 3.

```cpp
SemanticAnalyzer analyzer;
if (analyzer.analyze(*program)) {
    IrGenerator generator(analyzer.info());
    IrProgram ir = generator.generate(*program);
    printIr(ir, std::cout);
}
```

## Phase 4: Code generation

The code generator (`src/codegen/`, details in `docs/CODEGEN.md`) translates the intermediate
code into x86-64 assembly (GNU / AT&T syntax) for Windows or Linux, and `--build` assembles
and links it with gcc. The two targets differ only in which registers carry the arguments
of runtime calls, so the same generator serves both.

How the program is laid out:

- every value is 8 bytes (int, double, bool, pointer to a length-prefixed string);
- globals live in `.bss`, locals and temporaries in stack slots below `rbp`;
- calls pass arguments on the stack and return the result in `rax`;
- printing, reading, string comparison and runtime errors are calls into a small C runtime,
  which `--build` links in with gcc.

Compiled programs behave exactly like `compiler --run`: same output, same runtime error
messages (array index, division by zero, endless recursion), same exit codes.

Runtime checks are part of the generated code: every array access compares the index with
the size, integer and float division check for zero, and calls are counted so endless
recursion stops at 100000 nested calls instead of crashing.

```
compiler --build program.mini -o demo     executable (demo.exe on Windows)
compiler -S program.mini                  assembly for this computer (program.s)
compiler -S --target linux program.mini   assembly for another target (windows or linux)
```

Example: `func int sq(int n) { return n * n; }` becomes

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

| File | Contents |
|------|----------|
| `src/codegen/target.h`, `target.cpp` | Windows / Linux differences |
| `src/codegen/asm_writer.h`, `asm_writer.cpp` | writing assembly text, string literals |
| `src/codegen/frame.h`, `frame.cpp` | stack frame layout |
| `src/codegen/codegen.h`, `codegen_program.cpp` | the generator class, functions, globals |
| `src/codegen/codegen_values.cpp` | loading and storing values, runtime calls |
| `src/codegen/codegen_arith.cpp` | arithmetic and comparisons |
| `src/codegen/codegen_flow.cpp` | jumps, print, read |
| `src/codegen/codegen_calls.cpp` | calls, return, arrays |
| `src/codegen/runtime.h`, `runtime_source.cpp` | the C runtime linked into every program |
| `src/codegen/builder.h`, `builder.cpp` | running gcc |

The generated code is deliberately simple (every value goes through memory); Phase 5,
the optimizer, improves it.

## Phase 5: Optimizer and final demo

`-O` turns on the optimizer (`src/opt/`, details in `docs/OPTIMIZER.md`). It rewrites the
intermediate code in rounds until nothing changes:

- **constant folding**: `2 * 3` becomes `6`, with the same wrap-around and division rules as
  the interpreter; division by zero is never folded, so it still fails at run time;
- **constant and copy propagation** inside each basic block;
- **dead code**: assignments nobody reads, unused locals, temporary copies;
- **jumps**: `if (true)` / `if (false)` / `while (false)`, jumps to jumps, unreachable code
  after `return`, unused labels.

After code generation a **peephole** pass removes stores that are loaded straight back and
jumps to the next line.

```
compiler -O program.mini            optimized intermediate code and a report
compiler --build -O program.mini    optimized executable
```

Example report for `tests/run_cg_math.mini`: 194 -> 142 IR instructions, and the assembly
shrinks from 862 to 461 lines. The optimized program prints exactly the same output.

| File | Contents |
|------|----------|
| `src/opt/optimizer.h`, `optimizer.cpp` | the optimizer class, its rounds and report |
| `src/opt/opt_fold.cpp` | constant folding |
| `src/opt/opt_propagate.cpp` | constant and copy propagation |
| `src/opt/opt_dead.cpp` | dead code |
| `src/opt/opt_jumps.cpp` | jumps and unreachable code |
| `src/opt/peephole.h`, `peephole.cpp` | assembly peephole pass |

**Final demo.** `demo/demo.mini` is a small program in the mini language (functions,
recursion, loops, arrays, floats, strings). `.\demo\run_demo.ps1` (or `bash demo/run_demo.sh`)
builds the compiler, runs the program with the interpreter, builds it as an optimized
native executable and runs that. The transcript, screenshots and screen recording are
in [`docs/DEMO.md`](docs/DEMO.md).

## Tests

| File | Purpose |
|------|---------|
| `tests/sample.mini` | valid program covering every token class |
| `tests/errors.mini` | one example of each lexical error |
| `tests/parse_ok.mini` | uses every grammar rule; must parse |
| `tests/parse_errors.mini` | one example of each syntax error (8 reported in one run) |
| `tests/parse_recovery.mini` | an error in a function header and a missing `}` are each reported once |
| `tests/parse_edge_ok.mini` | byte order mark, smallest/largest integers; must parse |
| `tests/too_deep.mini` | 300 nested parentheses give an error, not a crash |
| `tests/sem_errors.mini` | one example of each semantic error (35 reported in one run) |
| `tests/run_*.mini` | programs run with `compiler --run` and built with `compiler --build`; both outputs must match `tests/run_*.expected` (input from `run_*.input`) |
| `tests/run_cg_*.mini`, `tests/run_div_zero.mini` | Phase 4 edge cases: integer wrap-around, float printing, many arguments, deep recursion, large local arrays, strings with `\0` |
| `tests/run_opt_*.mini` | Phase 5: programs full of constants, dead code and constant conditions, to check the optimizer changes nothing the program prints |

Run them all after building:
```
.\tests\run_tests.ps1        (Windows)
bash tests/run_tests.sh       (Linux / macOS / Git Bash)
make check                    (same, via make)
```
Each `tests/run_*.mini` program is checked four times: with `compiler --run`, with
`compiler --run -O`, as a native executable built with `compiler --build`, and built with
`compiler --build -O`. All four must print the same output.

Every push to GitHub builds the project and runs the tests on Linux and Windows (see the Actions tab).
