// Owner: PS/CSC/23/0208  (Phase 4, Part 8)

#include <cstddef>
#include "codegen.h"

void CodeGenerator::genParam(const Instr& in) { pendingArgs_.push_back(in.a); }

void CodeGenerator::genCall(const Instr& in) {
    size_t n = static_cast<size_t>(in.count);
    if (n > pendingArgs_.size()) n = pendingArgs_.size();
    std::vector<Operand> args(pendingArgs_.end() - static_cast<std::ptrdiff_t>(n), pendingArgs_.end());
    pendingArgs_.resize(pendingArgs_.size() - n);

    std::string ok = newLabel();
    out_.ins("cmpq " + AsmWriter::immediate(kMaxCallDepth) + ", mini_depth(%rip)");
    out_.ins("jl " + ok);
    callRuntime("mini_error_overflow", {Arg::imm(in.line)});
    out_.label(ok);
    out_.ins("incq mini_depth(%rip)");

    long long bytes = (8 * static_cast<long long>(n) + 15) / 16 * 16;
    if (bytes > 0) {
        out_.ins("subq " + AsmWriter::immediate(bytes) + ", %rsp");
        for (size_t i = 0; i < n; i++) {
            load(args[i], "%rax");
            out_.ins("movq %rax, " + std::to_string(8 * i) + "(%rsp)");
        }
    }
    out_.ins("call " + functionSymbol(in.label));
    if (bytes > 0) out_.ins("addq " + AsmWriter::immediate(bytes) + ", %rsp");
    out_.ins("decq mini_depth(%rip)");
    if (!in.dst.isNone()) store("%rax", in.dst);
}

void CodeGenerator::genReturn(const Instr& in) {
    if (in.a.isNone()) out_.ins("xorl %eax, %eax");
    else load(in.a, "%rax");
    emitEpilogue();
}

void CodeGenerator::genArray(const Instr& in) {
    std::string loop = newLabel();
    std::string done = newLabel();
    arrayBase(in.dst, "%rax");
    load(Operand::intConst(in.count), "%rcx");
    out_.label(loop);
    out_.ins("testq %rcx, %rcx");
    out_.ins("je " + done);
    out_.ins("movq $0, (%rax)");
    out_.ins("addq $8, %rax");
    out_.ins("decq %rcx");
    out_.ins("jmp " + loop);
    out_.label(done);
}

void CodeGenerator::checkIndex(const Operand& array, int line) {
    std::string ok = newLabel();
    long long length = arrayLength(array);
    load(Operand::intConst(length), "%rdx");
    out_.ins("cmpq %rdx, %rax");
    out_.ins("jb " + ok);
    callRuntime("mini_error_index", {Arg::imm(line), Arg::reg("%rax"), Arg::address(strings_.cString(array.name)),
                                     Arg::imm(length)});
    out_.label(ok);
}

void CodeGenerator::genLoad(const Instr& in) {
    load(in.b, "%rax");
    checkIndex(in.a, in.line);
    arrayBase(in.a, "%rcx");
    out_.ins("movq (%rcx,%rax,8), %rax");
    store("%rax", in.dst);
}

void CodeGenerator::genStore(const Instr& in) {
    load(in.a, "%rax");
    checkIndex(in.dst, in.line);
    arrayBase(in.dst, "%rcx");
    load(in.b, "%rdx");
    out_.ins("movq %rdx, (%rcx,%rax,8)");
}
