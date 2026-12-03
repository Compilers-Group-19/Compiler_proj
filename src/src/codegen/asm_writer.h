// Owner: PS/CSC/23/0207  (Phase 4, Part 2)

#ifndef CODEGEN_ASM_WRITER_H
#define CODEGEN_ASM_WRITER_H

#include <map>
#include <sstream>
#include <string>

class AsmWriter {
public:
    void ins(const std::string& text);
    void label(const std::string& name);
    void directive(const std::string& text);
    void blank();
    std::string text() const { return out_.str(); }

    static std::string immediate(long long value);
    static std::string asciiLiteral(const std::string& bytes);

private:
    std::ostringstream out_;
};

class StringPool {
public:
    std::string miniString(const std::string& value);
    std::string cString(const std::string& value);
    void emit(AsmWriter& out) const;

private:
    std::map<std::string, std::string> mini_;
    std::map<std::string, std::string> c_;
    int count_ = 0;
};

#endif
