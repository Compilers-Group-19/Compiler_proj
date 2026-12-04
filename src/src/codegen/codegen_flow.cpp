// Owner: PS/CSC/23/0210  (Phase 4, Part 7)

#include "codegen.h"

void CodeGenerator::genJump(const Instr& in) {
    std::string target = blockLabel(in.label);
    if (in.op == Op::JUMP) {
        out_.ins("jmp " + target);
        return;
    }
    load(in.a, "%rax");
    out_.ins("testq %rax, %rax");
    out_.ins((in.op == Op::IF_FALSE ? "je " : "jne ") + target);
}

void CodeGenerator::genPrint(const Instr& in) {
    if (in.op == Op::PRINTLN) {
        callRuntime("mini_println", {});
        return;
    }
    switch (in.a.type) {
        case IrType::INT: callRuntime("mini_print_int", {Arg::of(in.a)}); return;
        case IrType::FLOAT: callRuntime("mini_print_float", {Arg::of(in.a)}); return;
        case IrType::BOOL: callRuntime("mini_print_bool", {Arg::of(in.a)}); return;
        case IrType::STRING: callRuntime("mini_print_string", {Arg::of(in.a)}); return;
        case IrType::VOID: return;
    }
}

void CodeGenerator::genRead(const Instr& in) {
    const char* reader = "mini_read_int";
    switch (in.dst.type) {
        case IrType::FLOAT: reader = "mini_read_float"; break;
        case IrType::BOOL: reader = "mini_read_bool"; break;
        case IrType::STRING: reader = "mini_read_string"; break;
        default: break;
    }
    callRuntime(reader, {Arg::imm(in.line)});
    store("%rax", in.dst);
}
