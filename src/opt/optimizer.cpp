#include <unordered_set>
#include "optimizer.h"

namespace opt {

std::string key(const Operand& o) { return (o.global ? "g:" : "l:") + o.name; }

bool isStorage(const Operand& o) { return o.kind == Operand::Kind::TEMP || o.kind == Operand::Kind::VAR; }

std::vector<Operand*> reads(Instr& in) {
    switch (in.op) {
        case Op::COPY:
        case Op::UNARY:
        case Op::INT_TO_FLOAT:
        case Op::IF_FALSE:
        case Op::IF_TRUE:
        case Op::PARAM:
        case Op::RETURN:
        case Op::PRINT: return {&in.a};
        case Op::BINARY: return {&in.a, &in.b};
        case Op::LOAD: return {&in.b};
        case Op::STORE: return {&in.a, &in.b};
        default: return {};
    }
}

Operand* written(Instr& in) {
    switch (in.op) {
        case Op::COPY:
        case Op::BINARY:
        case Op::UNARY:
        case Op::INT_TO_FLOAT:
        case Op::LOAD:
        case Op::READ:
        case Op::CALL: return isStorage(in.dst) ? &in.dst : nullptr;
        default: return nullptr;
    }
}

}

namespace {

int countInstructions(const IrProgram& p) {
    size_t n = p.main.code.size();
    for (const IrFunction& f : p.functions) n += f.code.size();
    return static_cast<int>(n);
}

}

OptStats Optimizer::run() {
    stats_ = OptStats{};
    stats_.instructionsBefore = countInstructions(program_);
    optimizeFunction(program_.main, true);
    for (IrFunction& f : program_.functions) optimizeFunction(f, false);
    stats_.instructionsAfter = countInstructions(program_);
    return stats_;
}

void Optimizer::optimizeFunction(IrFunction& fn, bool isMain) {
    int lastLine = fn.code.empty() ? 0 : fn.code.back().line;

    for (int round = 0; round < kMaxRounds; round++) {
        int folded = foldConstants(fn);
        int propagated = propagate(fn);
        int jumps = simplifyJumps(fn);
        int dead = removeDeadCode(fn);
        stats_.folded += folded;
        stats_.propagated += propagated;
        stats_.jumpsSimplified += jumps;
        stats_.deadRemoved += dead;
        stats_.rounds = round + 1 > stats_.rounds ? round + 1 : stats_.rounds;
        if (folded + propagated + jumps + dead == 0) break;
    }

    std::unordered_set<std::string> mentioned;
    for (const Instr& in : fn.code)
        for (const Operand* o : {&in.dst, &in.a, &in.b})
            if (opt::isStorage(*o) && !o->global) mentioned.insert(o->name);
    std::vector<IrVar> locals;
    for (const IrVar& v : fn.locals)
        if (v.arraySize >= 0 || mentioned.count(v.name) > 0) locals.push_back(v);
    stats_.localsRemoved += static_cast<int>(fn.locals.size() - locals.size());
    fn.locals.swap(locals);

    int newLast = fn.code.empty() ? 0 : fn.code.back().line;
    if (!isMain && newLast != lastLine) {
        Instr end;
        end.op = Op::LABEL;
        end.label = "Lend";
        end.line = lastLine;
        fn.code.push_back(end);
    }
}
