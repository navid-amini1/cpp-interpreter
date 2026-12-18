#ifndef EXPRINTER_STATEMENTS_HPP
#define EXPRINTER_STATEMENTS_HPP

#include <string>
#include <vector>

#include "Expr.hpp"
#include "SymbolTable.hpp"

class Statement
{
public:
    virtual ~Statement() = default;

    virtual void print() const = 0;
    // nullptr means continue. A non-null result belongs to the enclosing call.
    virtual ValueDescriptor *evaluate(SymbolTable &symbolTable) const = 0;
};

class Statements
{
public:
    ~Statements();

    void addStatement(Statement *statement);
    ValueDescriptor *evaluate(SymbolTable &symbolTable) const;
    void print() const;

private:
    std::vector<Statement *> statements;
};

class AssignmentStatement final : public Statement
{
public:
    AssignmentStatement(std::string variableName,
                        ExprNode *expression);
    ~AssignmentStatement() override;

    ValueDescriptor *evaluate(SymbolTable &symbolTable) const override;
    void print() const override;
    void printInline() const;

private:
    std::string variableName;
    ExprNode *expression;
};

class PrintStatement final : public Statement
{
public:
    explicit PrintStatement(ExprNode *expression);
    ~PrintStatement() override;

    ValueDescriptor *evaluate(SymbolTable &symbolTable) const override;
    void print() const override;

private:
    ExprNode *expression;
};

class ForStatement final : public Statement
{
public:
    ForStatement(std::string loopVariable, RangeExpression *rangeExpression, Statements *body);
    ~ForStatement() override;

    ValueDescriptor *evaluate(SymbolTable &symbolTable) const override;
    void print() const override;

private:
    std::string loopVariable;
    RangeExpression *rangeExpression;
    Statements *body;
};

class WhileStatement final : public Statement

{
public:
    WhileStatement(ExprNode *condition, Statements *body);
    ~WhileStatement() override;

    ValueDescriptor *evaluate(SymbolTable &symbolTable) const override;
    void print() const override;

private:
    ExprNode *condition;
    Statements *body;
};

class IfStatement final : public Statement
{
public:
    IfStatement() = default;
    ~IfStatement() override;

    void addClause(ExprNode *condition, Statements *suite);
    void setElseSuite(Statements *suite);

    ValueDescriptor *evaluate(SymbolTable &symbolTable) const override;
    void print() const override;

private:
    std::vector<ExprNode *> conditions;
    std::vector<Statements *> suites;
    Statements *elseSuite{nullptr};
};

class ElementAssignment final : public Statement
{
public:
    ElementAssignment(Token variable, ExprNode *index, ExprNode *expression);
    ~ElementAssignment() override;

    ValueDescriptor *evaluate(SymbolTable &symbolTable) const override;
    void print() const override;

private:
    Token variable;
    ExprNode *index;
    ExprNode *expression;
};

class AppendStatement final : public Statement
{
public:
    AppendStatement(Token keyword, ExprNode *listExpression, ExprNode *valueExpression);
    ~AppendStatement() override;

    ValueDescriptor *evaluate(SymbolTable &symbolTable) const override;
    void print() const override;

private:
    Token keyword;
    ExprNode *listExpression;
    ExprNode *valueExpression;
};

#endif // EXPRINTER_STATEMENTS_HPP
