// Owner: PS/CSC/23/XXXX  (Phase 4, Part 1)

#ifndef CODEGEN_TARGET_H
#define CODEGEN_TARGET_H

#include <string>

struct Target {
    enum class Os { WINDOWS, LINUX };

    Os os = Os::LINUX;

    static Target host();
    static bool fromName(const std::string& name, Target& out);

    std::string name() const;
    const char* argRegister(int index) const;
    std::string executableSuffix() const;
    bool needsStackNote() const { return os == Os::LINUX; }
};

#endif
