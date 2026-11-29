// Owner: PS/CSC/23/213 (Phase 3, Part 10)
// Driver for the `compiler` program: runs every phase built so far.
//
//   compiler file.mini         scan, parse, check, print the intermediate code
//   compiler --run file.mini   the same, then run the intermediate code
//                              (prints only the program's own output)
//
// Exit codes: 0 = success, 1 = lexical/syntax/semantic errors,
//             2 = file or usage error, 3 = runtime error (--run only).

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

// Same convention as the other drivers: when started without a file argument
// (e.g. double-clicked), keep the window open so the result can be read.
static void waitIfInteractive(bool interactive) {
    if (!interactive) return;
    std::cout << "\nPress Enter to exit...";
    std::cin.get();
}

static int finish(int code, bool interactive) {
    waitIfInteractive(interactive);
    return code;
}

int main(int argc, char* argv[]) {
    std::string path;
    bool run = false;
    bool interactive = false;

    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--run") run = true;
        else if (path.empty()) path = arg;
        else {
            std::cerr << "Usage: compiler [--run] <source-file>\n";
            return 2;
        }
    }
    if (path.empty() && argc <= 1) {
        interactive = true;
        std::cout << "Mini language compiler (Phase 3: semantic analysis + intermediate code)\n";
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
        std::cerr << "Usage: compiler [--run] <source-file>\n";
        return finish(2, interactive);
    }
    std::stringstream buffer;
    buffer << in.rdbuf();

    // Phase 1: scan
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

    // Phase 2: parse
    Parser parser(std::move(tokens));
    std::unique_ptr<Program> program = parser.parse();
    if (parser.errorCount() > 0) {
        for (const std::string& e : parser.errors()) std::cout << e << "\n";
        std::cout << "\n" << parser.errorCount() << " syntax error(s)\n";
        std::cout << "RESULT: FAILED - fix syntax errors first (exit code 1)\n";
        return finish(1, interactive);
    }

    // Phase 3a: semantic analysis
    SemanticAnalyzer analyzer;
    if (!analyzer.analyze(*program)) {
        for (const std::string& e : analyzer.errors()) std::cout << e << "\n";
        std::cout << "\n" << analyzer.errorCount() << " semantic error(s)\n";
        std::cout << "RESULT: FAILED - semantic errors found (exit code 1)\n";
        return finish(1, interactive);
    }

    // Phase 3b: intermediate code
    IrGenerator generator(analyzer.info());
    IrProgram ir = generator.generate(*program);

    if (run) {
        IrInterpreter interpreter(ir, std::cin, std::cout);
        if (!interpreter.run()) {
            std::cout.flush();
            std::cout << interpreter.error() << "\n";
            return finish(3, interactive);
        }
        return finish(0, interactive);
    }

    std::cout << "Intermediate code (three-address code)\n" << std::string(50, '-') << "\n";
    printIr(ir, std::cout);
    std::cout << std::string(50, '-') << "\n";
    std::cout << "RESULT: SUCCESS - no semantic errors, intermediate code generated (exit code 0)\n";
    return finish(0, interactive);
}
