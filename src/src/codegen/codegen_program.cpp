// Owner: PS/CSC/23/0212  (Phase 4, Part 4)

#include "codegen.h"

std::string CodeGenerator::generate() {
    out_ = AsmWriter{};
    strings_ = StringPool{};
    localLabels_ = 0;

    out_.directive(".text");
    out_.blank();

    fnIndex_ = 0;
    emitFunction(program_.main, "mini_main", true);
    for (const IrFunction& f : program_.functions) {
        fnIndex_++;
        emitFunction(f, functionSymbol(f.name), false);
    }

    emitGlobals();
    strings_.emit(out_);
    if (target_.needsStackNote()) out_.directive(".section .note.GNU-stack,\"\",@progbits");
    return out_.text();
}

void CodeGenerator::emitGlobals() {
    out_.directive(".data");
    out_.directive(".balign 8");
    out_.label("mini_depth");
    out_.directive(".quad 1");
    out_.blank();

    if (program_.globals.empty()) return;
    out_.directive(".bss");
    for (const IrVar& g : program_.globals) {
        long long bytes = g.arraySize >= 0 ? 8LL * g.arraySize : 8;
        out_.directive(".balign 8");
        out_.label(globalSymbol(g.name));
        out_.directive(".zero " + std::to_string(bytes > 0 ? bytes : 8));
    }
    out_.blank();
}

void CodeGenerator::emitFunction(const IrFunction& fn, const std::string& symbol, bool isMain) {
    fn_ = &fn;
    frame_.build(fn);
    pendingArgs_.clear();

    if (isMain) out_.directive(".globl " + symbol);
    out_.label(symbol);
    emitPrologue();

    for (const Instr& in : fn.code) emitInstr(in);

    if (isMain || fn.returnType == IrType::VOID) {
        out_.ins("xorl %eax, %eax");
        emitEpilogue();
    } else {
        int line = fn.code.empty() ? 0 : fn.code.back().line;
        callRuntime("mini_error_no_return", {Arg::imm(line), Arg::address(strings_.cString(fn.name))});
    }
    out_.blank();
    fn_ = nullptr;
}

void CodeGenerator::emitPrologue() {
    out_.ins("pushq %rbp");
    out_.ins("movq %rsp, %rbp");
    long long size = frame_.size();
    if (size > FrameLayout::kPageSize) {
        std::string loop = newLabel();
        out_.ins("movabsq " + AsmWriter::immediate(size) + ", %rax");
        out_.label(loop);
        out_.ins("subq " + AsmWriter::immediate(FrameLayout::kPageSize) + ", %rsp");
        out_.ins("orq $0, (%rsp)");
        out_.ins("subq " + AsmWriter::immediate(FrameLayout::kPageSize) + ", %rax");
        out_.ins("cmpq " + AsmWriter::immediate(FrameLayout::kPageSize) + ", %rax");
        out_.ins("ja " + loop);
        out_.ins("subq %rax, %rsp");
        out_.ins("orq $0, (%rsp)");
    } else {
        out_.ins("subq " + AsmWriter::immediate(size) + ", %rsp");
    }
}

void CodeGenerator::emitEpilogue() {
    out_.ins("movq %rbp, %rsp");
    out_.ins("popq %rbp");
    out_.ins("ret");
}

void CodeGenerator::emitInstr(const Instr& in) {
    switch (in.op) {
        case Op::LABEL: out_.label(blockLabel(in.label)); return;
        case Op::COPY: genCopy(in); return;
        case Op::BINARY: genBinary(in); return;
        case Op::UNARY: genUnary(in); return;
        case Op::INT_TO_FLOAT: genIntToFloat(in); return;
        case Op::JUMP:
        case Op::IF_FALSE:
        case Op::IF_TRUE: genJump(in); return;
        case Op::PARAM: genParam(in); return;
        case Op::CALL: genCall(in); return;
        case Op::RETURN: genReturn(in); return;
        case Op::ARRAY: genArray(in); return;
        case Op::LOAD: genLoad(in); return;
        case Op::STORE: genStore(in); return;
        case Op::PRINT:
        case Op::PRINTLN: genPrint(in); return;
        case Op::READ: genRead(in); return;
    }
}

std::string CodeGenerator::functionSymbol(const std::string& name) const { return "mini_f_" + name; }

std::string CodeGenerator::globalSymbol(const std::string& name) const { return "mini_g_" + name; }

std::string CodeGenerator::blockLabel(const std::string& label) const {
    return ".Lmini_" + std::to_string(fnIndex_) + "_" + label;
}

std::string CodeGenerator::newLabel() { return ".Lmini_k" + std::to_string(localLabels_++); }
