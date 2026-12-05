// Owner: PS/CSC/23/0211 (Phase 4, Part 6)

#include "codegen.h"

namespace {

bool isComparison(TokenType op) {
    switch (op) {
        case TokenType::EQ:
        case TokenType::NEQ:
        case TokenType::LT:
        case TokenType::LE:
        case TokenType::GT:
        case TokenType::GE: return true;
        default: return false;
    }
}

const char* intSetCondition(TokenType op) {
    switch (op) {
        case TokenType::EQ: return "sete";
        case TokenType::NEQ: return "setne";
        case TokenType::LT: return "setl";
        case TokenType::LE: return "setle";
        case TokenType::GT: return "setg";
        default: return "setge";
    }
}

}

void CodeGenerator::genBinary(const Instr& in) {
    switch (in.a.type) {
        case IrType::INT:
            if (isComparison(in.oper)) genIntCompare(in);
            else if (in.oper == TokenType::SLASH || in.oper == TokenType::PERCENT) genIntDivision(in);
            else genIntArithmetic(in);
            return;
        case IrType::FLOAT:
            if (isComparison(in.oper)) genFloatCompare(in);
            else genFloatArithmetic(in);
            return;
        case IrType::BOOL: genIntCompare(in); return;
        case IrType::STRING: genStringCompare(in); return;
        case IrType::VOID: return;
    }
}

void CodeGenerator::genIntArithmetic(const Instr& in) {
    load(in.a, "%rax");
    load(in.b, "%rcx");
    switch (in.oper) {
        case TokenType::PLUS: out_.ins("addq %rcx, %rax"); break;
        case TokenType::MINUS: out_.ins("subq %rcx, %rax"); break;
        default: out_.ins("imulq %rcx, %rax"); break;
    }
    store("%rax", in.dst);
}

void CodeGenerator::genIntDivision(const Instr& in) {
    std::string nonZero = newLabel();
    std::string general = newLabel();
    std::string done = newLabel();
    bool quotient = in.oper == TokenType::SLASH;

    load(in.b, "%rcx");
    out_.ins("testq %rcx, %rcx");
    out_.ins("jne " + nonZero);
    callRuntime("mini_error_div_zero", {Arg::imm(in.line)});
    out_.label(nonZero);

    load(in.b, "%rcx");
    out_.ins("cmpq $-1, %rcx");
    out_.ins("jne " + general);
    if (quotient) {
        load(in.a, "%rax");
        out_.ins("negq %rax");
    } else {
        out_.ins("xorl %eax, %eax");
    }
    out_.ins("jmp " + done);

    out_.label(general);
    load(in.a, "%rax");
    out_.ins("cqto");
    out_.ins("idivq %rcx");
    if (!quotient) out_.ins("movq %rdx, %rax");
    out_.label(done);
    store("%rax", in.dst);
}

void CodeGenerator::genFloatArithmetic(const Instr& in) {
    if (in.oper == TokenType::SLASH) {
        std::string ok = newLabel();
        loadFloat(in.b, "%xmm1");
        out_.ins("xorpd %xmm2, %xmm2");
        out_.ins("ucomisd %xmm2, %xmm1");
        out_.ins("jp " + ok);
        out_.ins("jne " + ok);
        callRuntime("mini_error_div_zero", {Arg::imm(in.line)});
        out_.label(ok);
    }
    loadFloat(in.a, "%xmm0");
    loadFloat(in.b, "%xmm1");
    switch (in.oper) {
        case TokenType::PLUS: out_.ins("addsd %xmm1, %xmm0"); break;
        case TokenType::MINUS: out_.ins("subsd %xmm1, %xmm0"); break;
        case TokenType::STAR: out_.ins("mulsd %xmm1, %xmm0"); break;
        default: out_.ins("divsd %xmm1, %xmm0"); break;
    }
    storeFloat("%xmm0", in.dst);
}

void CodeGenerator::genIntCompare(const Instr& in) {
    load(in.a, "%rax");
    load(in.b, "%rcx");
    out_.ins("cmpq %rcx, %rax");
    out_.ins(std::string(intSetCondition(in.oper)) + " %al");
    out_.ins("movzbq %al, %rax");
    store("%rax", in.dst);
}

void CodeGenerator::genFloatCompare(const Instr& in) {
    loadFloat(in.a, "%xmm0");
    loadFloat(in.b, "%xmm1");
    switch (in.oper) {
        case TokenType::EQ:
            out_.ins("ucomisd %xmm1, %xmm0");
            out_.ins("sete %al");
            out_.ins("setnp %cl");
            out_.ins("andb %cl, %al");
            break;
        case TokenType::NEQ:
            out_.ins("ucomisd %xmm1, %xmm0");
            out_.ins("setne %al");
            out_.ins("setp %cl");
            out_.ins("orb %cl, %al");
            break;
        case TokenType::GT:
            out_.ins("ucomisd %xmm1, %xmm0");
            out_.ins("seta %al");
            break;
        case TokenType::GE:
            out_.ins("ucomisd %xmm1, %xmm0");
            out_.ins("setae %al");
            break;
        case TokenType::LT:
            out_.ins("ucomisd %xmm0, %xmm1");
            out_.ins("seta %al");
            break;
        default:
            out_.ins("ucomisd %xmm0, %xmm1");
            out_.ins("setae %al");
            break;
    }
    out_.ins("movzbq %al, %rax");
    store("%rax", in.dst);
}

void CodeGenerator::genStringCompare(const Instr& in) {
    callRuntime("mini_str_eq", {Arg::of(in.a), Arg::of(in.b)});
    if (in.oper == TokenType::NEQ) out_.ins("xorq $1, %rax");
    store("%rax", in.dst);
}
