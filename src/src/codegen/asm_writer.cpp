// Owner: PS/CSC/23/0207 (Phase 4, Part 2)

#include "asm_writer.h"

void AsmWriter::ins(const std::string& text) { out_ << "    " << text << "\n"; }

void AsmWriter::label(const std::string& name) { out_ << name << ":\n"; }

void AsmWriter::directive(const std::string& text) { out_ << "    " << text << "\n"; }

void AsmWriter::blank() { out_ << "\n"; }

std::string AsmWriter::immediate(long long value) { return "$" + std::to_string(value); }

std::string AsmWriter::asciiLiteral(const std::string& bytes) {
    static const char digits[] = "01234567";
    std::string out = "\"";
    for (unsigned char c : bytes) {
        if (c == '"' || c == '\\') {
            out += '\\';
            out += static_cast<char>(c);
        } else if (c >= 0x20 && c < 0x7f) {
            out += static_cast<char>(c);
        } else {
            out += '\\';
            out += digits[(c >> 6) & 7];
            out += digits[(c >> 3) & 7];
            out += digits[c & 7];
        }
    }
    return out + "\"";
}

std::string StringPool::miniString(const std::string& value) {
    auto found = mini_.find(value);
    if (found != mini_.end()) return found->second;
    std::string label = ".Lmini_s" + std::to_string(count_++);
    mini_[value] = label;
    return label;
}

std::string StringPool::cString(const std::string& value) {
    auto found = c_.find(value);
    if (found != c_.end()) return found->second;
    std::string label = ".Lmini_c" + std::to_string(count_++);
    c_[value] = label;
    return label;
}

void StringPool::emit(AsmWriter& out) const {
    if (mini_.empty() && c_.empty()) return;
    out.directive(".data");
    for (const auto& entry : mini_) {
        out.directive(".balign 8");
        out.label(entry.second);
        out.directive(".quad " + std::to_string(entry.first.size()));
        if (!entry.first.empty()) out.directive(".ascii " + AsmWriter::asciiLiteral(entry.first));
    }
    for (const auto& entry : c_) {
        out.label(entry.second);
        out.directive(".asciz " + AsmWriter::asciiLiteral(entry.first));
    }
    out.blank();
}
