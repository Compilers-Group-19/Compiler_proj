#include <unordered_map>
#include <unordered_set>
#include "optimizer.h"

namespace {

bool isJump(const Instr& in) { return in.op == Op::JUMP || in.op == Op::IF_FALSE || in.op == Op::IF_TRUE; }

int resolveConstantConditions(std::vector<Instr>& code) {
    int changes = 0;
    std::vector<Instr> kept;
    kept.reserve(code.size());
    for (Instr& in : code) {
        if ((in.op == Op::IF_FALSE || in.op == Op::IF_TRUE) && in.a.kind == Operand::Kind::BOOL) {
            changes++;
            bool taken = (in.op == Op::IF_TRUE) == in.a.boolValue;
            if (!taken) continue;
            in.op = Op::JUMP;
            in.a = Operand::none();
        }
        kept.push_back(in);
    }
    code.swap(kept);
    return changes;
}

std::string finalTarget(const std::vector<Instr>& code, const std::unordered_map<std::string, size_t>& where,
                        std::string label) {
    std::unordered_set<std::string> seen;
    while (seen.insert(label).second) {
        auto found = where.find(label);
        if (found == where.end()) break;
        size_t i = found->second;
        while (i < code.size() && code[i].op == Op::LABEL) i++;
        if (i >= code.size() || code[i].op != Op::JUMP) break;
        label = code[i].label;
    }
    return label;
}

int threadJumps(std::vector<Instr>& code) {
    std::unordered_map<std::string, size_t> where;
    for (size_t i = 0; i < code.size(); i++)
        if (code[i].op == Op::LABEL) where[code[i].label] = i;

    int changes = 0;
    for (Instr& in : code) {
        if (!isJump(in)) continue;
        std::string target = finalTarget(code, where, in.label);
        if (target != in.label) {
            in.label = target;
            changes++;
        }
    }
    return changes;
}

int removeUnreachable(std::vector<Instr>& code) {
    int changes = 0;
    std::vector<Instr> kept;
    kept.reserve(code.size());
    bool reachable = true;
    for (const Instr& in : code) {
        if (in.op == Op::LABEL) reachable = true;
        if (!reachable) {
            changes++;
            continue;
        }
        kept.push_back(in);
        if (in.op == Op::JUMP || in.op == Op::RETURN) reachable = false;
    }
    code.swap(kept);
    return changes;
}

bool jumpsToNext(const std::vector<Instr>& code, size_t i) {
    for (size_t j = i + 1; j < code.size() && code[j].op == Op::LABEL; j++)
        if (code[j].label == code[i].label) return true;
    return false;
}

int removeUselessJumps(std::vector<Instr>& code) {
    int changes = 0;
    std::vector<Instr> kept;
    kept.reserve(code.size());
    for (size_t i = 0; i < code.size(); i++) {
        if (isJump(code[i]) && jumpsToNext(code, i)) {
            changes++;
            continue;
        }
        kept.push_back(code[i]);
    }
    code.swap(kept);
    return changes;
}

int removeUnusedLabels(std::vector<Instr>& code) {
    std::unordered_set<std::string> used;
    for (const Instr& in : code)
        if (isJump(in)) used.insert(in.label);

    int changes = 0;
    std::vector<Instr> kept;
    kept.reserve(code.size());
    for (const Instr& in : code) {
        if (in.op == Op::LABEL && used.count(in.label) == 0) {
            changes++;
            continue;
        }
        kept.push_back(in);
    }
    code.swap(kept);
    return changes;
}

}

int Optimizer::simplifyJumps(IrFunction& fn) {
    int changes = 0;
    changes += resolveConstantConditions(fn.code);
    changes += threadJumps(fn.code);
    changes += removeUnreachable(fn.code);
    changes += removeUselessJumps(fn.code);
    changes += removeUnusedLabels(fn.code);
    return changes;
}
