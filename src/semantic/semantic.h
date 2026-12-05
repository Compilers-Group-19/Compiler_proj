// Owner: PS/CSC/23/0208  (Phase 3, Part 2)

#ifndef SEMANTIC_SEMANTIC_H
#define SEMANTIC_SEMANTIC_H

#include <string>
#include <unordered_map>
#include <vector>
#include "../ast.h"
#include "symbol_table.h"
#include "types.h"

struct SemanticInfo {
    std::unordered_map<const Expr*, Type> exprTypes;
    std::unordered_map<const Node*, const Symbol*> symbols;
    std::unordered_map<const FuncDecl*, std::vector<const Symbol*>> params;

    Type typeOf(const Expr* e) const {
        auto it = exprTypes.find(e);
        return it == exprTypes.end() ? Type::error() : it->second;
    }
    const Symbol* symbolOf(const Node* n) const {
        auto it = symbols.find(n);
        return it == symbols.end() ? nullptr : it->second;
    }
};

class SemanticAnalyzer {
public:
    bool analyze(const Program& program);

    int errorCount() const { return static_cast<int>(errors_.size()); }
    const std::vector<std::string>& errors() const { return errors_; }
    const SemanticInfo& info() const { return info_; }

private:
    SymbolTable symbols_;
    SemanticInfo info_;
    struct Message {
        int line, column;
        std::string text;
    };
    std::vector<Message> messages_;
    std::vector<std::string> errors_;
    const Symbol* currentFunction_ = nullptr;

    void error(int line, int column, const std::string& message);
    void error(const Node& at, const std::string& message);
    void collectFunctions(const Program& program);
    static std::string aType(const Type& t);

    void checkFunction(const FuncDecl& f);
    void checkVarDecl(const VarDecl& d);
    bool alwaysReturns(const Stmt* s) const;

    void checkStmt(const Stmt* s);
    void checkBlock(const BlockStmt& b, bool newScope);
    void checkBody(const Stmt* body, const char* owner);
    void checkCondition(const Expr* e, const char* owner);
    void checkFor(const ForStmt& s);
    void checkReturn(const ReturnStmt& s);
    void checkPrint(const PrintStmt& s);
    void checkRead(const ReadStmt& s);

    Type checkExpr(const Expr* e);
    Type valueOf(const Expr* e);
    Type checkVariable(const VariableExpr& e);
    Type checkIndex(const IndexExpr& e);
    Type checkUnary(const UnaryExpr& e);
    Type checkBinary(const BinaryExpr& e);
    Type checkAssign(const AssignExpr& e);
    Type checkCall(const CallExpr& e);
};

#endif
