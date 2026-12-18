#ifndef EXPRINTER_FUNCTIONS_HPP
#define EXPRINTER_FUNCTIONS_HPP

#include "Statements.hpp"
#include <map>

struct FunctionDefinition
{
    explicit FunctionDefinition(const std::string &name) : name{name} {}
    FunctionDefinition(const FunctionDefinition &) = delete;
    FunctionDefinition &operator=(const FunctionDefinition &) = delete;
    ~FunctionDefinition() { delete body; }

    std::string name;
    std::vector<std::string> parameters;
    Statements *body = nullptr;
};

struct FunctionTable
{
    std::map<std::string, FunctionDefinition> definitions;
};

struct Program
{
    Program() = default;
    Program(const Program &) = delete;
    Program &operator=(const Program &) = delete;
    ~Program() { delete body; }

    FunctionTable functions;
    Statements *body = nullptr;
};

class FunctionCallExpr final : public ExprNode
{
public:
    explicit FunctionCallExpr(const Token &name) : ExprNode{name} {}
    ~FunctionCallExpr() override;
    void addArgument(ExprNode *argument) { arguments.push_back(argument); }
    void print(std::ostream &output = std::cout) const override;
    ValueDescriptor *evaluate(const SymbolTable &caller) const override;

private:
    std::vector<ExprNode *> arguments;
};

class CallStatement final : public Statement
{
public:
    explicit CallStatement(FunctionCallExpr *call) : call{call} {}
    ~CallStatement() override { delete call; }
    void print() const override;
    ValueDescriptor *evaluate(SymbolTable &locals) const override;

private:
    FunctionCallExpr *call;
};

class ReturnStatement final : public Statement
{
public:
    explicit ReturnStatement(ExprNode *value) : value{value} {}
    ~ReturnStatement() override { delete value; }
    void print() const override;
    ValueDescriptor *evaluate(SymbolTable &locals) const override;

private:
    ExprNode *value;
};

#endif
