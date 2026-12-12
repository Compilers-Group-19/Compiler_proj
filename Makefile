# Owner: PS/CSC/23/0213
CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -static

# scanner = main.cpp + the scanner files (everything except the parser files)
# parser  = everything except the scanner's main.cpp
ALL_SRC      := $(wildcard src/*.cpp)
HDR          := $(wildcard src/*.h)
PARSER_FILES := src/main_parser.cpp src/ast_printer.cpp $(wildcard src/parser*.cpp)
SCANNER_SRC  := $(filter-out $(PARSER_FILES),$(ALL_SRC))
PARSER_SRC   := $(filter-out src/main.cpp,$(ALL_SRC))

# The parser program is built once its driver (src/main_parser.cpp) exists.
TARGETS := scanner
ifneq ($(wildcard src/main_parser.cpp),)
TARGETS += parser
endif

PHASE3_FILES := src/semantic/types.h \
                src/semantic/symbol_table.h \
                src/semantic/symbol_table.cpp \
                src/semantic/semantic.h \
                src/semantic/semantic_core.cpp \
                src/semantic/semantic_decls.cpp \
                src/semantic/semantic_stmts.cpp \
                src/semantic/semantic_exprs.cpp \
                src/ir/ir.h \
                src/ir/ir_printer.cpp \
                src/ir/ir_gen.h \
                src/ir/ir_gen_stmts.cpp \
                src/ir/ir_gen_exprs.cpp \
                src/ir/ir_interpreter.h \
                src/ir/ir_interpreter.cpp \
                src/driver/main_compiler.cpp
PHASE3_SRC   := $(wildcard src/semantic/*.cpp src/ir/*.cpp src/driver/*.cpp)
PHASE3_HDR   := $(wildcard src/semantic/*.h src/ir/*.h)
COMPILER_SRC := $(filter-out src/main.cpp src/main_parser.cpp,$(ALL_SRC)) $(PHASE3_SRC)
ifeq ($(words $(wildcard $(PHASE3_FILES))),$(words $(PHASE3_FILES)))
TARGETS += compiler
endif

PHASE4_FILES := src/codegen/target.h \
                src/codegen/target.cpp \
                src/codegen/asm_writer.h \
                src/codegen/asm_writer.cpp \
                src/codegen/frame.h \
                src/codegen/frame.cpp \
                src/codegen/codegen.h \
                src/codegen/codegen_program.cpp \
                src/codegen/codegen_values.cpp \
                src/codegen/codegen_arith.cpp \
                src/codegen/codegen_flow.cpp \
                src/codegen/codegen_calls.cpp \
                src/codegen/runtime.h \
                src/codegen/runtime_source.cpp \
                src/codegen/builder.h \
                src/codegen/builder.cpp
COMPILER_DEFS :=
ifeq ($(words $(wildcard $(PHASE4_FILES))),$(words $(PHASE4_FILES)))
COMPILER_SRC += $(wildcard src/codegen/*.cpp)
PHASE3_HDR   += $(wildcard src/codegen/*.h)
COMPILER_DEFS := -DMINI_CODEGEN
endif

PHASE5_FILES := src/opt/optimizer.h \
                src/opt/optimizer.cpp \
                src/opt/opt_fold.cpp \
                src/opt/opt_propagate.cpp \
                src/opt/opt_dead.cpp \
                src/opt/opt_jumps.cpp \
                src/opt/peephole.h \
                src/opt/peephole.cpp
ifeq ($(words $(wildcard $(PHASE5_FILES))),$(words $(PHASE5_FILES)))
COMPILER_SRC  += $(wildcard src/opt/*.cpp)
PHASE3_HDR    += $(wildcard src/opt/*.h)
COMPILER_DEFS += -DMINI_OPT
endif

all: $(TARGETS)

scanner: $(SCANNER_SRC) $(HDR)
	$(CXX) $(CXXFLAGS) -o $@ $(SCANNER_SRC)

parser: $(PARSER_SRC) $(HDR)
	$(CXX) $(CXXFLAGS) -o $@ $(PARSER_SRC)

compiler: $(COMPILER_SRC) $(HDR) $(PHASE3_HDR)
	$(CXX) $(CXXFLAGS) $(COMPILER_DEFS) -o $@ $(COMPILER_SRC)

# Scanner tests (Phase 1). errors.mini is supposed to fail, hence the leading '-'.
test: scanner
	./scanner tests/sample.mini
	-./scanner tests/errors.mini

# Parser tests (Phase 2). parse_errors.mini is supposed to fail.
test-parser: parser
	./parser tests/sample.mini
	./parser tests/parse_ok.mini
	./parser tests/parse_edge_ok.mini
	-./parser tests/parse_errors.mini
	-./parser tests/parse_recovery.mini

test-compiler: compiler
	./compiler tests/sample.mini
	./compiler --run tests/run_functions.mini
	-./compiler tests/sem_errors.mini

test-codegen: compiler
	./compiler -S tests/run_functions.mini -o run_functions.s
	./compiler --build tests/run_functions.mini -o run_functions_demo
	./run_functions_demo

test-opt: compiler
	./compiler -O tests/run_opt_fold.mini
	-./compiler --run -O tests/run_opt_fold.mini
	./compiler -S -O tests/run_functions.mini -o run_functions_opt.s

demo: compiler
	bash demo/run_demo.sh

check: $(TARGETS)
	bash tests/run_tests.sh

clean:
	rm -f scanner parser compiler scanner.exe parser.exe compiler.exe run_functions.s run_functions_demo run_functions_demo.exe run_functions_opt.s

.PHONY: all test test-parser test-compiler test-codegen test-opt demo check clean
# owner: PS/CSC/23/0213
CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -static

# scanner = main.cpp + the scanner files (everything except the parser files)
# parser  = everything except the scanner's main.cpp
ALL_SRC      := $(wildcard src/*.cpp)
HDR          := $(wildcard src/*.h)
PARSER_FILES := src/main_parser.cpp src/ast_printer.cpp $(wildcard src/parser*.cpp)
SCANNER_SRC  := $(filter-out $(PARSER_FILES),$(ALL_SRC))
PARSER_SRC   := $(filter-out src/main.cpp,$(ALL_SRC))

# The parser program is built once its driver (src/main_parser.cpp) exists.
TARGETS := scanner
ifneq ($(wildcard src/main_parser.cpp),)
TARGETS += parser
endif

PHASE3_FILES := src/semantic/types.h \
                src/semantic/symbol_table.h \
                src/semantic/symbol_table.cpp \
                src/semantic/semantic.h \
                src/semantic/semantic_core.cpp \
                src/semantic/semantic_decls.cpp \
                src/semantic/semantic_stmts.cpp \
                src/semantic/semantic_exprs.cpp \
                src/ir/ir.h \
                src/ir/ir_printer.cpp \
                src/ir/ir_gen.h \
                src/ir/ir_gen_stmts.cpp \
                src/ir/ir_gen_exprs.cpp \
                src/ir/ir_interpreter.h \
                src/ir/ir_interpreter.cpp \
                src/driver/main_compiler.cpp
PHASE3_SRC   := $(wildcard src/semantic/*.cpp src/ir/*.cpp src/driver/*.cpp)
PHASE3_HDR   := $(wildcard src/semantic/*.h src/ir/*.h)
COMPILER_SRC := $(filter-out src/main.cpp src/main_parser.cpp,$(ALL_SRC)) $(PHASE3_SRC)
ifeq ($(words $(wildcard $(PHASE3_FILES))),$(words $(PHASE3_FILES)))
TARGETS += compiler
endif

PHASE4_FILES := src/codegen/target.h \
                src/codegen/target.cpp \
                src/codegen/asm_writer.h \
                src/codegen/asm_writer.cpp \
                src/codegen/frame.h \
                src/codegen/frame.cpp \
                src/codegen/codegen.h \
                src/codegen/codegen_program.cpp \
                src/codegen/codegen_values.cpp \
                src/codegen/codegen_arith.cpp \
                src/codegen/codegen_flow.cpp \
                src/codegen/codegen_calls.cpp \
                src/codegen/runtime.h \
                src/codegen/runtime_source.cpp \
                src/codegen/builder.h \
                src/codegen/builder.cpp
COMPILER_DEFS :=
ifeq ($(words $(wildcard $(PHASE4_FILES))),$(words $(PHASE4_FILES)))
COMPILER_SRC += $(wildcard src/codegen/*.cpp)
PHASE3_HDR   += $(wildcard src/codegen/*.h)
COMPILER_DEFS := -DMINI_CODEGEN
endif

PHASE5_FILES := src/opt/optimizer.h \
                src/opt/optimizer.cpp \
                src/opt/opt_fold.cpp \
                src/opt/opt_propagate.cpp \
                src/opt/opt_dead.cpp \
                src/opt/opt_jumps.cpp \
                src/opt/peephole.h \
                src/opt/peephole.cpp
ifeq ($(words $(wildcard $(PHASE5_FILES))),$(words $(PHASE5_FILES)))
COMPILER_SRC  += $(wildcard src/opt/*.cpp)
PHASE3_HDR    += $(wildcard src/opt/*.h)
COMPILER_DEFS += -DMINI_OPT
endif

all: $(TARGETS)

scanner: $(SCANNER_SRC) $(HDR)
	$(CXX) $(CXXFLAGS) -o $@ $(SCANNER_SRC)

parser: $(PARSER_SRC) $(HDR)
	$(CXX) $(CXXFLAGS) -o $@ $(PARSER_SRC)

compiler: $(COMPILER_SRC) $(HDR) $(PHASE3_HDR)
	$(CXX) $(CXXFLAGS) $(COMPILER_DEFS) -o $@ $(COMPILER_SRC)

# Scanner tests (Phase 1). errors.mini is supposed to fail, hence the leading '-'.
test: scanner
	./scanner tests/sample.mini
	-./scanner tests/errors.mini

# Parser tests (Phase 2). parse_errors.mini is supposed to fail.
test-parser: parser
	./parser tests/sample.mini
	./parser tests/parse_ok.mini
	./parser tests/parse_edge_ok.mini
	-./parser tests/parse_errors.mini
	-./parser tests/parse_recovery.mini

test-compiler: compiler
	./compiler tests/sample.mini
	./compiler --run tests/run_functions.mini
	-./compiler tests/sem_errors.mini

test-codegen: compiler
	./compiler -S tests/run_functions.mini -o run_functions.s
	./compiler --build tests/run_functions.mini -o run_functions_demo
	./run_functions_demo

test-opt: compiler
	./compiler -O tests/run_opt_fold.mini
	-./compiler --run -O tests/run_opt_fold.mini
	./compiler -S -O tests/run_functions.mini -o run_functions_opt.s

demo: compiler
	bash demo/run_demo.sh

check: $(TARGETS)
	bash tests/run_tests.sh

clean:
	rm -f scanner parser compiler scanner.exe parser.exe compiler.exe run_functions.s run_functions_demo run_functions_demo.exe run_functions_opt.s

.PHONY: all test test-parser test-compiler test-codegen test-opt demo check clean
