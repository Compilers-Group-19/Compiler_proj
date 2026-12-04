// Owner: PS/CSC/23/0212  (Phase 4, Part 4)

#ifndef CODEGEN_CODEGEN_H
#define CODEGEN_CODEGEN_H

#include <string>
#include <vector>
#include "../ir/ir.h"
#include "asm_writer.h"
#include "frame.h"
#include "target.h"

class CodeGenerator {
public:
    static constexpr long long kMaxCallDepth = 100000;

    CodeGenerator(const IrProgram& program, const Target& target) : program_(program), target_(target) {}

    std::string generate();

private:
    struct Arg {
        enum class Kind { OPERAND, IMMEDIATE, ADDRESS, REGISTER };
        Kind kind = Kind::IMMEDIATE;
        Operand operand;
        long long value = 0;
        std::string text;

        static Arg of(const Operand& o);
        static Arg imm(long long v);
        static Arg address(const std::string& label);
        static Arg reg(const std::string& name);
    };

    const IrProgram& program_;
    Target target_;
    AsmWriter out_;
    StringPool strings_;
    FrameLayout frame_;
    const IrFunction* fn_ = nullptr;
    int fnIndex_ = 0;
    int localLabels_ = 0;
    std::vector<Operand> pendingArgs_;

    void emitGlobals();
    void emitFunction(const IrFunction& fn, const std::string& symbol, bool isMain);
    void emitPrologue();
    void emitEpilogue();
    void emitInstr(const Instr& in);

    std::string functionSymbol(const std::string& name) const;
    std::string globalSymbol(const std::string& name) const;
    std::string blockLabel(const std::string& label) const;
    std::string newLabel();

    std::string location(const Operand& o) const;
    void load(const Operand& o, const std::string& reg);
    void store(const std::string& reg, const Operand& o);
    void loadFloat(const Operand& o, const std::string& xmm);
    void storeFloat(const std::string& xmm, const Operand& o);
    void arrayBase(const Operand& array, const std::string& reg);
    long long arrayLength(const Operand& array) const;
    void callRuntime(const std::string& name, const std::vector<Arg>& args);

    void genCopy(const Instr& in);
    void genUnary(const Instr& in);
    void genIntToFloat(const Instr& in);

    void genBinary(const Instr& in);
    void genIntArithmetic(const Instr& in);
    void genIntDivision(const Instr& in);
    void genFloatArithmetic(const Instr& in);
    void genIntCompare(const Instr& in);
    void genFloatCompare(const Instr& in);
    void genStringCompare(const Instr& in);

    void genJump(const Instr& in);
    void genPrint(const Instr& in);
    void genRead(const Instr& in);

    void genParam(const Instr& in);
    void genCall(const Instr& in);
    void genReturn(const Instr& in);
    void genArray(const Instr& in);
    void genLoad(const Instr& in);
    void genStore(const Instr& in);
    void checkIndex(const Operand& array, int line);
};

#endif
