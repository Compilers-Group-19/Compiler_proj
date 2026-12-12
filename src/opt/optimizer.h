#ifndef OPT_OPTIMIZER_H
#define OPT_OPTIMIZER_H

#include <string>
#include <vector>
#include "../ir/ir.h"

struct OptStats {
    int instructionsBefore = 0;
    int instructionsAfter = 0;
    int folded = 0;
    int propagated = 0;
    int deadRemoved = 0;
    int jumpsSimplified = 0;
    int localsRemoved = 0;
    int rounds = 0;
};

namespace opt {

std::string key(const Operand& o);
bool isStorage(const Operand& o);
std::vector<Operand*> reads(Instr& in);
Operand* written(Instr& in);

}

class Optimizer {
public:
    static constexpr int kMaxRounds = 20;

    explicit Optimizer(IrProgram& program) : program_(program) {}

    OptStats run();

private:
    IrProgram& program_;
    OptStats stats_;

    void optimizeFunction(IrFunction& fn, bool isMain);
    int foldConstants(IrFunction& fn);
    int propagate(IrFunction& fn);
    int removeDeadCode(IrFunction& fn);
    int simplifyJumps(IrFunction& fn);
};

#endif
