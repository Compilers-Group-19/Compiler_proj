// Owner: PS/CSC/23/0208  (Phase 4, Part 10)

#include "builder.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include "runtime.h"

namespace {

std::string quote(const std::string& s) { return "\"" + s + "\""; }

std::string compilerCommand() {
    const char* cc = std::getenv("MINI_CC");
    return (cc && *cc) ? cc : "gcc";
}

}

bool writeTextFile(const std::string& path, const std::string& text) {
    std::ofstream out(path, std::ios::binary);
    if (!out) return false;
    out << text;
    return static_cast<bool>(out);
}

std::string replaceExtension(const std::string& path, const std::string& extension) {
    size_t slash = path.find_last_of("/\\");
    size_t dot = path.find_last_of('.');
    if (dot == std::string::npos || (slash != std::string::npos && dot < slash)) return path + extension;
    return path.substr(0, dot) + extension;
}

bool buildExecutable(const std::string& assembly, const std::string& output, const Target& target,
                     std::string& error) {
    std::string asmPath = output + ".build.s";
    std::string runtimePath = output + ".runtime.c";
    if (!writeTextFile(asmPath, assembly) || !writeTextFile(runtimePath, runtimeSource())) {
        error = "cannot write temporary files next to '" + output + "'";
        return false;
    }

    std::string command = quote(compilerCommand()) + " -O2 -o " + quote(output) + " " + quote(asmPath) + " " +
                          quote(runtimePath);
    if (target.os == Target::Os::WINDOWS) command += " -static";
    else command += " -pthread";

#ifdef _WIN32
    int status = std::system(quote(command).c_str());
#else
    int status = std::system(command.c_str());
#endif

    std::remove(asmPath.c_str());
    std::remove(runtimePath.c_str());
    if (status != 0) {
        error = "the assembler/linker failed (" + compilerCommand() +
                "). Make sure gcc is installed and on the PATH, or set MINI_CC.";
        return false;
    }
    return true;
}
