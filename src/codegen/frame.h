// Owner: PS/CSC/23/0208  (Phase 4, Part 3)

#ifndef CODEGEN_FRAME_H
#define CODEGEN_FRAME_H

#include <string>
#include <unordered_map>
#include "../ir/ir.h"

class FrameLayout {
public:
    static constexpr long long kShadowSpace = 32;
    static constexpr long long kPageSize = 4096;

    void build(const IrFunction& fn);

    bool has(const std::string& name) const { return slots_.count(name) != 0; }
    long long offset(const std::string& name) const;
    long long arraySize(const std::string& name) const;
    long long size() const { return size_; }

private:
    std::unordered_map<std::string, long long> slots_;
    std::unordered_map<std::string, long long> arrays_;
    long long used_ = 0;
    long long size_ = 0;

    void addScalar(const std::string& name);
    void addArray(const std::string& name, long long count);
    void addOperand(const Operand& o);
};

#endif
