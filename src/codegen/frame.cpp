// Owner: PS/CSC/23/0206  (Phase 4, Part 3)

#include "frame.h"

void FrameLayout::build(const IrFunction& fn) {
    slots_.clear();
    arrays_.clear();
    used_ = 0;

    for (size_t i = 0; i < fn.params.size(); i++) slots_[fn.params[i].name] = 16 + 8 * static_cast<long long>(i);

    for (const IrVar& v : fn.locals) {
        if (v.arraySize >= 0) addArray(v.name, v.arraySize);
        else addScalar(v.name);
    }
    for (const Instr& in : fn.code) {
        addOperand(in.dst);
        addOperand(in.a);
        addOperand(in.b);
    }

    long long total = used_ + kShadowSpace;
    size_ = (total + 15) / 16 * 16;
}

long long FrameLayout::offset(const std::string& name) const { return slots_.at(name); }

long long FrameLayout::arraySize(const std::string& name) const {
    auto found = arrays_.find(name);
    return found == arrays_.end() ? -1 : found->second;
}

void FrameLayout::addScalar(const std::string& name) {
    if (slots_.count(name)) return;
    used_ += 8;
    slots_[name] = -used_;
}

void FrameLayout::addArray(const std::string& name, long long count) {
    if (slots_.count(name)) return;
    used_ += 8 * count;
    slots_[name] = -used_;
    arrays_[name] = count;
}

void FrameLayout::addOperand(const Operand& o) {
    if ((o.kind == Operand::Kind::TEMP || o.kind == Operand::Kind::VAR) && !o.global) addScalar(o.name);
}
