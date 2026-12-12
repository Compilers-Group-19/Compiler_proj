// Owner: PS/CSC/23/0208
#include <sstream>
#include <vector>
#include "peephole.h"

namespace {

const std::string kIndent = "    ";

bool startsWith(const std::string& s, const std::string& prefix) { return s.compare(0, prefix.size(), prefix) == 0; }

bool splitMove(const std::string& line, std::string& from, std::string& to) {
    if (!startsWith(line, kIndent + "movq ")) return false;
    std::string rest = line.substr(kIndent.size() + 5);
    size_t comma = rest.rfind(", ");
    if (comma == std::string::npos) return false;
    from = rest.substr(0, comma);
    to = rest.substr(comma + 2);
    return !from.empty() && !to.empty();
}

bool isRegister(const std::string& operand) { return !operand.empty() && operand[0] == '%'; }

bool isGeneralRegister(const std::string& operand) {
    return isRegister(operand) && operand.compare(0, 4, "%xmm") != 0;
}

std::string labelOf(const std::string& line) {
    if (line.empty() || line[0] == ' ' || line.back() != ':') return "";
    return line.substr(0, line.size() - 1);
}

}

std::string peephole(const std::string& assembly, int& removed) {
    removed = 0;
    std::vector<std::string> lines;
    std::istringstream in(assembly);
    for (std::string line; std::getline(in, line);) lines.push_back(line);

    std::vector<std::string> out;
    out.reserve(lines.size());
    for (size_t i = 0; i < lines.size(); i++) {
        const std::string& line = lines[i];

        if (startsWith(line, kIndent + "jmp ") && i + 1 < lines.size() &&
            labelOf(lines[i + 1]) == line.substr(kIndent.size() + 4)) {
            removed++;
            continue;
        }

        std::string from, to, storedFrom, storedTo;
        if (!out.empty() && splitMove(line, from, to) && splitMove(out.back(), storedFrom, storedTo) &&
            storedFrom == "%rax" && !isRegister(storedTo) && from == storedTo && isGeneralRegister(to)) {
            removed++;
            if (to == "%rax") continue;
            out.push_back(kIndent + "movq %rax, " + to);
            continue;
        }

        out.push_back(line);
    }

    std::string result;
    for (const std::string& line : out) result += line + "\n";
    return result;
}
