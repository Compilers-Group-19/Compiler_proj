// Owner: PS/CSC/23/0215  (Phase 4, Part 1)

#include "target.h"

Target Target::host() {
    Target t;
#ifdef _WIN32
    t.os = Os::WINDOWS;
#else
    t.os = Os::LINUX;
#endif
    return t;
}

bool Target::fromName(const std::string& name, Target& out) {
    if (name == "windows") {
        out.os = Os::WINDOWS;
        return true;
    }
    if (name == "linux") {
        out.os = Os::LINUX;
        return true;
    }
    return false;
}

std::string Target::name() const { return os == Os::WINDOWS ? "windows" : "linux"; }

const char* Target::argRegister(int index) const {
    static const char* const windows[] = {"%rcx", "%rdx", "%r8", "%r9"};
    static const char* const sysv[] = {"%rdi", "%rsi", "%rdx", "%rcx"};
    if (index < 0 || index > 3) return nullptr;
    return os == Os::WINDOWS ? windows[index] : sysv[index];
}

std::string Target::executableSuffix() const { return os == Os::WINDOWS ? ".exe" : ""; }
