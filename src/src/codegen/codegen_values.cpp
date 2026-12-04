// Owner: PS/CSC/23/0214  (Phase 4, Part 5)

#include <cstdint>
#include <cstring>
#include <limits>
#include "codegen.h"

namespace {

long long floatBits(double v) {
    std::int64_t bits = 0;
    std::memcpy(&bits, &v, sizeof bits);
    return static_cast<long long>(bits);
}

bool fitsImm32(long long v) {
    return v >= std::numeric_limits<std::int32_t>::min() && v <= std::numeric_limits<std::int32_t>::max();
}

std::string loadConstant(long long v, const std::string& reg) {
    if (fitsImm32(v)) return "movq " + AsmWriter::immediate(v) + ", " + reg;
    return "movabsq " + AsmWriter::immediate(v) + ", " + reg;
}

}

CodeGenerator::Arg CodeGenerator::Arg::of(const Operand& o) {
    Arg a;
    a.kind = Kind::OPERAND;
    a.operand = o;
    return a;
}

CodeGenerator::Arg CodeGenerator::Arg::imm(long long v) {
    Arg a;
    a.kind = Kind::IMMEDIATE;
    a.value = v;
    return a;
}

CodeGenerator::Arg CodeGenerator::Arg::address(const std::string& label) {
    Arg a;
    a.kind = Kind::ADDRESS;
    a.text = label;
    return a;
}

CodeGenerator::Arg CodeGenerator::Arg::reg(const std::string& name) {
    Arg a;
    a.kind = Kind::REGISTER;
    a.text = name;
    return a;
}

std::string CodeGenerator::location(const Operand& o) const {
    if (o.global) return globalSymbol(o.name) + "(%rip)";
    return std::to_string(frame_.offset(o.name)) + "(%rbp)";
}

void CodeGenerator::load(const Operand& o, const std::string& reg) {
    switch (o.kind) {
        case Operand::Kind::INT: out_.ins(loadConstant(o.intValue, reg)); return;
        case Operand::Kind::FLOAT: out_.ins(loadConstant(floatBits(o.floatValue), reg)); return;
        case Operand::Kind::BOOL: out_.ins(loadConstant(o.boolValue ? 1 : 0, reg)); return;
        case Operand::Kind::STRING:
            out_.ins("leaq " + strings_.miniString(o.stringValue) + "(%rip), " + reg);
            return;
        case Operand::Kind::TEMP:
        case Operand::Kind::VAR: out_.ins("movq " + location(o) + ", " + reg); return;
        case Operand::Kind::NONE: out_.ins("xorl %eax, %eax"); return;
    }
}

void CodeGenerator::store(const std::string& reg, const Operand& o) {
    if (o.kind != Operand::Kind::TEMP && o.kind != Operand::Kind::VAR) return;
    out_.ins("movq " + reg + ", " + location(o));
}

void CodeGenerator::loadFloat(const Operand& o, const std::string& xmm) {
    load(o, "%rax");
    out_.ins("movq %rax, " + xmm);
}

void CodeGenerator::storeFloat(const std::string& xmm, const Operand& o) {
    out_.ins("movq " + xmm + ", %rax");
    store("%rax", o);
}

void CodeGenerator::arrayBase(const Operand& array, const std::string& reg) {
    out_.ins("leaq " + location(array) + ", " + reg);
}

long long CodeGenerator::arrayLength(const Operand& array) const {
    if (!array.global) return frame_.arraySize(array.name);
    for (const IrVar& g : program_.globals)
        if (g.name == array.name) return g.arraySize;
    return -1;
}

void CodeGenerator::callRuntime(const std::string& name, const std::vector<Arg>& args) {
    for (size_t i = 0; i < args.size(); i++) {
        const Arg& a = args[i];
        std::string reg = target_.argRegister(static_cast<int>(i));
        switch (a.kind) {
            case Arg::Kind::OPERAND: load(a.operand, reg); break;
            case Arg::Kind::IMMEDIATE: out_.ins(loadConstant(a.value, reg)); break;
            case Arg::Kind::ADDRESS: out_.ins("leaq " + a.text + "(%rip), " + reg); break;
            case Arg::Kind::REGISTER: out_.ins("movq " + a.text + ", " + reg); break;
        }
    }
    out_.ins("call " + name);
}

void CodeGenerator::genCopy(const Instr& in) {
    if (in.dst.isNone()) return;
    load(in.a, "%rax");
    store("%rax", in.dst);
}

void CodeGenerator::genUnary(const Instr& in) {
    load(in.a, "%rax");
    if (in.oper == TokenType::NOT) out_.ins("xorq $1, %rax");
    else if (in.a.type == IrType::FLOAT) out_.ins("btcq $63, %rax");
    else out_.ins("negq %rax");
    store("%rax", in.dst);
}

void CodeGenerator::genIntToFloat(const Instr& in) {
    load(in.a, "%rax");
    out_.ins("cvtsi2sdq %rax, %xmm0");
    storeFloat("%xmm0", in.dst);
}
