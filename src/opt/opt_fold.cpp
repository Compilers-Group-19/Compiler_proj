//owner: PS/CSC/23/0207
#include "optimizer.h"

namespace {

using Bits = unsigned long long;

long long wrapped(Bits v) { return static_cast<long long>(v); }

template <typename T>
bool compare(TokenType op, T a, T b, bool& result) {
    switch (op) {
        case TokenType::EQ: result = a == b; return true;
        case TokenType::NEQ: result = a != b; return true;
        case TokenType::LT: result = a < b; return true;
        case TokenType::LE: result = a <= b; return true;
        case TokenType::GT: result = a > b; return true;
        case TokenType::GE: result = a >= b; return true;
        default: return false;
    }
}

bool foldInt(TokenType op, long long x, long long y, Operand& result) {
    switch (op) {
        case TokenType::PLUS: result = Operand::intConst(wrapped(static_cast<Bits>(x) + static_cast<Bits>(y))); return true;
        case TokenType::MINUS: result = Operand::intConst(wrapped(static_cast<Bits>(x) - static_cast<Bits>(y))); return true;
        case TokenType::STAR: result = Operand::intConst(wrapped(static_cast<Bits>(x) * static_cast<Bits>(y))); return true;
        case TokenType::SLASH:
        case TokenType::PERCENT:
            if (y == 0) return false;
            if (y == -1) {
                result = Operand::intConst(op == TokenType::SLASH ? wrapped(0 - static_cast<Bits>(x)) : 0);
                return true;
            }
            result = Operand::intConst(op == TokenType::SLASH ? x / y : x % y);
            return true;
        default: {
            bool flag = false;
            if (!compare(op, x, y, flag)) return false;
            result = Operand::boolConst(flag);
            return true;
        }
    }
}

bool foldFloat(TokenType op, double x, double y, Operand& result) {
    switch (op) {
        case TokenType::PLUS: result = Operand::floatConst(x + y); return true;
        case TokenType::MINUS: result = Operand::floatConst(x - y); return true;
        case TokenType::STAR: result = Operand::floatConst(x * y); return true;
        case TokenType::SLASH:
            if (y == 0.0) return false;
            result = Operand::floatConst(x / y);
            return true;
        default: {
            bool flag = false;
            if (!compare(op, x, y, flag)) return false;
            result = Operand::boolConst(flag);
            return true;
        }
    }
}

bool foldBinary(const Instr& in, Operand& result) {
    const Operand& a = in.a;
    const Operand& b = in.b;
    if (!a.isConst() || !b.isConst() || a.kind != b.kind) return false;
    switch (a.kind) {
        case Operand::Kind::INT: return foldInt(in.oper, a.intValue, b.intValue, result);
        case Operand::Kind::FLOAT: return foldFloat(in.oper, a.floatValue, b.floatValue, result);
        case Operand::Kind::BOOL:
            if (in.oper != TokenType::EQ && in.oper != TokenType::NEQ) return false;
            result = Operand::boolConst((a.boolValue == b.boolValue) == (in.oper == TokenType::EQ));
            return true;
        case Operand::Kind::STRING:
            if (in.oper != TokenType::EQ && in.oper != TokenType::NEQ) return false;
            result = Operand::boolConst((a.stringValue == b.stringValue) == (in.oper == TokenType::EQ));
            return true;
        default: return false;
    }
}

bool foldUnary(const Instr& in, Operand& result) {
    const Operand& a = in.a;
    if (in.oper == TokenType::NOT) {
        if (a.kind != Operand::Kind::BOOL) return false;
        result = Operand::boolConst(!a.boolValue);
        return true;
    }
    if (a.kind == Operand::Kind::INT) {
        result = Operand::intConst(wrapped(0 - static_cast<Bits>(a.intValue)));
        return true;
    }
    if (a.kind == Operand::Kind::FLOAT) {
        result = Operand::floatConst(-a.floatValue);
        return true;
    }
    return false;
}

bool isInt(const Operand& o, long long v) { return o.kind == Operand::Kind::INT && o.intValue == v; }

void makeCopy(Instr& in, const Operand& value) {
    in.op = Op::COPY;
    in.a = value;
    in.b = Operand::none();
}

bool simplifyAlgebra(Instr& in) {
    if (in.a.type != IrType::INT || in.b.type != IrType::INT) return false;
    switch (in.oper) {
        case TokenType::PLUS:
            if (isInt(in.a, 0)) { makeCopy(in, in.b); return true; }
            if (isInt(in.b, 0)) { makeCopy(in, in.a); return true; }
            return false;
        case TokenType::MINUS:
            if (isInt(in.b, 0)) { makeCopy(in, in.a); return true; }
            if (opt::isStorage(in.a) && opt::isStorage(in.b) && opt::key(in.a) == opt::key(in.b)) {
                makeCopy(in, Operand::intConst(0));
                return true;
            }
            return false;
        case TokenType::STAR:
            if (isInt(in.a, 1)) { makeCopy(in, in.b); return true; }
            if (isInt(in.b, 1)) { makeCopy(in, in.a); return true; }
            if (isInt(in.a, 0) || isInt(in.b, 0)) { makeCopy(in, Operand::intConst(0)); return true; }
            return false;
        case TokenType::SLASH:
            if (isInt(in.b, 1)) { makeCopy(in, in.a); return true; }
            return false;
        case TokenType::PERCENT:
            if (isInt(in.b, 1) || isInt(in.b, -1)) { makeCopy(in, Operand::intConst(0)); return true; }
            return false;
        default: return false;
    }
}

}

int Optimizer::foldConstants(IrFunction& fn) {
    int changes = 0;
    for (Instr& in : fn.code) {
        Operand result;
        switch (in.op) {
            case Op::BINARY:
                if (foldBinary(in, result)) {
                    makeCopy(in, result);
                    changes++;
                } else if (simplifyAlgebra(in)) {
                    changes++;
                }
                break;
            case Op::UNARY:
                if (foldUnary(in, result)) {
                    makeCopy(in, result);
                    changes++;
                }
                break;
            case Op::INT_TO_FLOAT:
                if (in.a.kind == Operand::Kind::INT) {
                    makeCopy(in, Operand::floatConst(static_cast<double>(in.a.intValue)));
                    changes++;
                }
                break;
            default: break;
        }
    }
    return changes;
}
