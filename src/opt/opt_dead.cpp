#include <unordered_map>
#include "optimizer.h"

namespace {

bool nonZero(const Operand& o) {
    if (o.kind == Operand::Kind::INT) return o.intValue != 0;
    if (o.kind == Operand::Kind::FLOAT) return o.floatValue != 0.0;
    return false;
}

bool canFail(const Instr& in) {
    if (in.op != Op::BINARY) return false;
    if (in.oper == TokenType::SLASH || in.oper == TokenType::PERCENT) return !nonZero(in.b);
    return false;
}

bool removable(const Instr& in) {
    switch (in.op) {
        case Op::COPY:
        case Op::UNARY:
        case Op::INT_TO_FLOAT: return true;
        case Op::BINARY: return !canFail(in);
        default: return false;
    }
}

bool selfCopy(const Instr& in) {
    return in.op == Op::COPY && opt::isStorage(in.a) && opt::isStorage(in.dst) &&
           opt::key(in.a) == opt::key(in.dst);
}

}

int Optimizer::removeDeadCode(IrFunction& fn) {
    std::unordered_map<std::string, int> uses;
    std::unordered_map<std::string, int> defs;
    for (Instr& in : fn.code) {
        for (Operand* use : opt::reads(in))
            if (opt::isStorage(*use)) uses[opt::key(*use)]++;
        if (Operand* dst = opt::written(in)) defs[opt::key(*dst)]++;
    }

    int changes = 0;
    std::vector<Instr> kept;
    kept.reserve(fn.code.size());

    for (size_t i = 0; i < fn.code.size(); i++) {
        Instr in = fn.code[i];
        if (selfCopy(in)) {
            changes++;
            continue;
        }

        Operand* dst = opt::written(in);
        bool unused = dst != nullptr && !dst->global && uses[opt::key(*dst)] == 0;
        if (unused && removable(in)) {
            changes++;
            continue;
        }
        if (unused && in.op == Op::CALL) {
            in.dst = Operand::none();
            changes++;
        }

        dst = opt::written(in);
        if (dst != nullptr && dst->kind == Operand::Kind::TEMP && i + 1 < fn.code.size()) {
            const Instr& next = fn.code[i + 1];
            std::string k = opt::key(*dst);
            if (next.op == Op::COPY && opt::isStorage(next.a) && opt::key(next.a) == k &&
                opt::isStorage(next.dst) && next.dst.type == dst->type && uses[k] == 1 && defs[k] == 1) {
                in.dst = next.dst;
                kept.push_back(in);
                i++;
                changes++;
                continue;
            }
        }
        kept.push_back(in);
    }

    fn.code.swap(kept);
    return changes;
}
