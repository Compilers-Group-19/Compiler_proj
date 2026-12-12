// Owner: PS/CSC/23/0208  (Phase 4, Part 10)
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include "../ir/ir.h"
#include "../ir/ir_gen.h"
#include "../ir/ir_interpreter.h"
#include "../parser.h"
#include "../scanner.h"
#include "../semantic/semantic.h"

#ifdef MINI_CODEGEN
#include "../codegen/builder.h"
#include "../codegen/codegen.h"
#include "../codegen/target.h"
#endif

#ifdef MINI_OPT
#include "../opt/optimizer.h"
#include "../opt/peephole.h"
#endif

namespace {

enum class Mode { IR, RUN, ASSEMBLY, BUILD };

const char* const kUsage =
    "Usage: compiler [--run | -S | --build] [-O] [-o <output>] [--target windows|linux] <source-file>\n"
    "  (no option)  print the intermediate code\n"
    "  --run        run the program\n"
    "  -S           write x86-64 assembly (<source>.s)\n"
    "  --build      write an executable (needs gcc)\n"
    "  -O           optimize the program first (works with every option above)\n";

void waitIfInteractive(bool interactive) {
    if (!interactive) return;
    std::cout << "\nPress Enter to exit...";
    std::cin.get();
}

int finish(int code, bool interactive) {
    waitIfInteractive(interactive);
    return code;
}

#ifdef MINI_OPT
void printStats(const OptStats& s) {
    std::cout << "Optimizer: " << s.instructionsBefore << " -> " << s.instructionsAfter << " instructions ("
              << s.folded << " folded, " << s.propagated << " propagated, " << s.deadRemoved << " dead, "
              << s.jumpsSimplified << " jump/label changes, " << s.localsRemoved
              << " unused local(s), " << s.rounds << " round(s))\n";
}
#endif

int usage() {
    std::cerr << kUsage;
    return 2;
}

}

int main(int argc, char* argv[]) {
    std::string path;
    std::string output;
    std::string targetName;
    Mode mode = Mode::IR;
    bool interactive = false;
    bool optimize = false;

    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--run") mode = Mode::RUN;
        else if (arg == "-S") mode = Mode::ASSEMBLY;
        else if (arg == "--build") mode = Mode::BUILD;
        else if (arg == "-O") optimize = true;
        else if (arg == "-o" && i + 1 < argc) output = argv[++i];
        else if (arg == "--target" && i + 1 < argc) targetName = argv[++i];
        else if (path.empty() && !arg.empty() && arg[0] != '-') path = arg;
        else return usage();
    }

#ifndef MINI_OPT
    if (optimize) {
        std::cerr << "Error: the optimizer (Phase 5) is not built into this compiler yet\n";
        return 2;
    }
#endif

#ifndef MINI_CODEGEN
    if (mode == Mode::ASSEMBLY || mode == Mode::BUILD || !targetName.empty() || !output.empty()) {
        std::cerr << "Error: code generation (Phase 4) is not built into this compiler yet\n";
        return 2;
    }
#else
    Target target = Target::host();
    if (!targetName.empty() && !Target::fromName(targetName, target)) {
        std::cerr << "Error: unknown target '" << targetName << "' (use windows or linux)\n";
        return 2;
    }
    if (mode == Mode::BUILD && target.os != Target::host().os) {
        std::cerr << "Error: --build can only make programs for this computer; use -S for other targets\n";
        return 2;
    }
#endif

    if (path.empty() && argc <= 1) {
        interactive = true;
        std::cout << "Mini language compiler\n";
        std::cout << "Enter path to a source file (e.g. tests\\sample.mini): ";
        std::getline(std::cin, path);
        if (path.size() >= 2 && path.front() == '"' && path.back() == '"') {
            path = path.substr(1, path.size() - 2);
        }
        std::cout << "\n";
    }

    std::ifstream in(path, std::ios::binary);
    if (path.empty() || !in) {
        std::cerr << "Error: cannot open file '" << path << "'\n";
        std::cerr << kUsage;
        return finish(2, interactive);
    }
    std::stringstream buffer;
    buffer << in.rdbuf();

    Scanner scanner(buffer.str());
    std::vector<Token> tokens = scanner.scanTokens();
    if (scanner.errorCount() > 0) {
        for (const Token& t : tokens) {
            if (t.type == TokenType::ERROR)
                std::cout << "Lexical error at line " << t.line << ", col " << t.column << ": " << t.lexeme << "\n";
        }
        std::cout << "\n" << scanner.errorCount() << " lexical error(s)\n";
        std::cout << "RESULT: FAILED - fix lexical errors first (exit code 1)\n";
        return finish(1, interactive);
    }

    Parser parser(std::move(tokens));
    std::unique_ptr<Program> program = parser.parse();
    if (parser.errorCount() > 0) {
        for (const std::string& e : parser.errors()) std::cout << e << "\n";
        std::cout << "\n" << parser.errorCount() << " syntax error(s)\n";
        std::cout << "RESULT: FAILED - fix syntax errors first (exit code 1)\n";
        return finish(1, interactive);
    }

    SemanticAnalyzer analyzer;
    if (!analyzer.analyze(*program)) {
        for (const std::string& e : analyzer.errors()) std::cout << e << "\n";
        std::cout << "\n" << analyzer.errorCount() << " semantic error(s)\n";
        std::cout << "RESULT: FAILED - semantic errors found (exit code 1)\n";
        return finish(1, interactive);
    }

    IrGenerator generator(analyzer.info());
    IrProgram ir = generator.generate(*program);

#ifdef MINI_OPT
    OptStats stats;
    if (optimize) stats = Optimizer(ir).run();
#endif

    if (mode == Mode::RUN) {
        IrInterpreter interpreter(ir, std::cin, std::cout);
        if (!interpreter.run()) {
            std::cout.flush();
            std::cout << interpreter.error() << "\n";
            return finish(3, interactive);
        }
        return finish(0, interactive);
    }

#ifdef MINI_CODEGEN
    if (mode == Mode::ASSEMBLY || mode == Mode::BUILD) {
        std::string assembly = CodeGenerator(ir, target).generate();
#ifdef MINI_OPT
        if (optimize) {
            int removedLines = 0;
            assembly = peephole(assembly, removedLines);
            if (mode == Mode::ASSEMBLY) {
                printStats(stats);
                std::cout << "Peephole: " << removedLines << " assembly line(s) removed or simplified\n";
            }
        }
#endif
        if (mode == Mode::ASSEMBLY) {
            if (output.empty()) output = replaceExtension(path, ".s");
            if (!writeTextFile(output, assembly)) {
                std::cerr << "Error: cannot write '" << output << "'\n";
                return 2;
            }
            std::cout << "RESULT: SUCCESS - " << target.name() << " x86-64 assembly written to " << output
                      << " (exit code 0)\n";
            return 0;
        }
        if (output.empty()) output = replaceExtension(path, target.executableSuffix());
        if (output == path) output += ".out";
        std::string suffix = target.executableSuffix();
        if (!suffix.empty() && (output.size() < suffix.size() ||
                                output.compare(output.size() - suffix.size(), suffix.size(), suffix) != 0))
            output += suffix;
        std::string error;
        if (!buildExecutable(assembly, output, target, error)) {
            std::cerr << "Error: " << error << "\n";
            std::cout << "RESULT: FAILED - could not build the executable (exit code 4)\n";
            return 4;
        }
        std::cout << "RESULT: SUCCESS - executable written to " << output << " (exit code 0)\n";
        return 0;
    }
#endif

    std::cout << "Intermediate code (three-address code)";
    if (optimize) std::cout << ", optimized";
    std::cout << "\n" << std::string(50, '-') << "\n";
    printIr(ir, std::cout);
    std::cout << std::string(50, '-') << "\n";
#ifdef MINI_OPT
    if (optimize) printStats(stats);
#endif
    std::cout << "RESULT: SUCCESS - no semantic errors, intermediate code generated (exit code 0)\n";
    return finish(0, interactive);
}
