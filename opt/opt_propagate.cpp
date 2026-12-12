#include <unordered_map>
#include "optimizer.h"

namespace {

using Facts = std::unordered_map<std::string, Operand>;

void forget(Facts& facts, const Operand& changed) {
    std::string k = opt::key(changed);
    facts.erase(k);
    for (auto it = facts.begin(); it != facts.end();) {
        if (opt::isStorage(it->second) && opt::key(it->second) == k) it = facts.erase(it);
        else ++it;
    }
}

void forgetGlobals(Facts& facts) {
    for (auto it = facts.begin(); it != facts.end();) {
        bool globalKey = it->first.compare(0, 2, "g:") == 0;
        bool globalValue = opt::isStorage(it->second) && it->second.global;
        if (globalKey || globalValue) it = facts.erase(it);
        else ++it;
    }
}

bool worthRemembering(const Instr& in, const Operand& dst) {
    if (in.op != Op::COPY || in.a.type != dst.type) return false;
    if (in.a.isConst()) return true;
    return opt::isStorage(in.a) && opt::key(in.a) != opt::key(dst);
}

}

int Optimizer::propagate(IrFunction& fn) {
    Facts facts;
    int changes = 0;

    for (Instr& in : fn.code) {
        if (in.op == Op::LABEL) {
            facts.clear();
            continue;
        }

        for (Operand* use : opt::reads(in)) {
            if (!opt::isStorage(*use)) continue;
            auto found = facts.find(opt::key(*use));
            if (found == facts.end()) continue;
            *use = found->second;
            changes++;
        }

        if (in.op == Op::CALL) forgetGlobals(facts);

        Operand* dst = opt::written(in);
        if (dst == nullptr) continue;
        forget(facts, *dst);
        if (worthRemembering(in, *dst)) facts[opt::key(*dst)] = in.a;
    }
    return changes;
}
