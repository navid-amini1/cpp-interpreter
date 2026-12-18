#ifndef EXPRINTER_EXPR_HPP
#define EXPRINTER_EXPR_HPP
#include <iostream>
#include <cstdint>
#include <vector>
#include "SymbolTable.hpp"
#include "Token.hpp"
#include "ValueDescriptor.hpp"

std::string where(const Token &token);

class ExprNode
{
public:
    explicit ExprNode(Token token);
    virtual ~ExprNode() = default;

    [[nodiscard]] const Token &token() const;
    virtual void print(std::ostream &output = std::cout) const = 0;
    [[nodiscard]] virtual ValueDescriptor *evaluate(const SymbolTable &symbolTable) const = 0;

private:
    Token expressionToken;
};

class BinaryExprNode final : public ExprNode
{
public:
    BinaryExprNode(Token token, ExprNode *left, ExprNode *right);
    ~BinaryExprNode() override;

    void print(std::ostream &output = std::cout) const override;
    [[nodiscard]] ValueDescriptor *evaluate(const SymbolTable &symbolTable) const override;

private:
    ExprNode *leftOperand;
    ExprNode *rightOperand;
};

class UnaryExprNode final : public ExprNode
{
public:
    UnaryExprNode(Token token, ExprNode *operand);
    ~UnaryExprNode() override;

    void print(std::ostream &output = std::cout) const override;
    [[nodiscard]] ValueDescriptor *evaluate(const SymbolTable &symbolTable) const override;

private:
    ExprNode *expression;
};

class IntegerLiteral final : public ExprNode
{
public:
    explicit IntegerLiteral(Token token);

    void print(std::ostream &output = std::cout) const override;
    [[nodiscard]] ValueDescriptor *evaluate(const SymbolTable &symbolTable) const override;
};

class Variable final : public ExprNode

{
public:
    explicit Variable(Token token);

    void print(std::ostream &output = std::cout) const override;
    [[nodiscard]] ValueDescriptor *evaluate(const SymbolTable &symbolTable) const override;
};

class DoubleLiteral final : public ExprNode
{
public:
    explicit DoubleLiteral(Token token);

    void print(std::ostream &output = std::cout) const override;
    [[nodiscard]] ValueDescriptor *evaluate(const SymbolTable &symbolTable) const override;
};

class BooleanLiteral final : public ExprNode
{
public:
    explicit BooleanLiteral(Token token);

    void print(std::ostream &output = std::cout) const override;
    [[nodiscard]] ValueDescriptor *evaluate(const SymbolTable &symbolTable) const override;
};

class StringLiteral final : public ExprNode
{
public:
    explicit StringLiteral(Token token);

    void print(std::ostream &output = std::cout) const override;
    [[nodiscard]] ValueDescriptor *evaluate(const SymbolTable &symbolTable) const override;
};

class StrConversion final : public ExprNode
{
public:
    StrConversion(Token token, ExprNode *argument);
    ~StrConversion() override;

    void print(std::ostream &output = std::cout) const override;
    [[nodiscard]] ValueDescriptor *evaluate(const SymbolTable &symbolTable) const override;

private:
    ExprNode *argument;
};

class InputExpression final : public ExprNode
{
public:
    explicit InputExpression(Token token);

    void print(std::ostream &output = std::cout) const override;
    [[nodiscard]] ValueDescriptor *evaluate(const SymbolTable &symbolTable) const override;
};

class IntConversion final : public ExprNode

{
public:
    IntConversion(Token token, ExprNode *argument);
    ~IntConversion() override;

    void print(std::ostream &output = std::cout) const override;
    [[nodiscard]] ValueDescriptor *evaluate(const SymbolTable &symbolTable) const override;

private:
    ExprNode *argument;
};

class FloatConversion final : public ExprNode

{
public:
    FloatConversion(Token token, ExprNode *argument);
    ~FloatConversion() override;

    void print(std::ostream &output = std::cout) const override;
    [[nodiscard]] ValueDescriptor *evaluate(const SymbolTable &symbolTable) const override;

private:
    ExprNode *argument;
};

class ListLiteral final : public ExprNode

{
public:
    explicit ListLiteral(Token token);
    ~ListLiteral() override;

    void addElement(ExprNode *element);
    void print(std::ostream &output = std::cout) const override;
    [[nodiscard]] ValueDescriptor *evaluate(const SymbolTable &symbolTable) const override;

private:
    std::vector<ExprNode *> elements;
};

std::int64_t evaluateIndex(const ExprNode *index, const SymbolTable &symbolTable);

void checkIndex(std::int64_t index, std::size_t length, const Token &token);

class SubscriptExpression final : public ExprNode
{
public:
    SubscriptExpression(Token token, ExprNode *target, ExprNode *index);
    ~SubscriptExpression() override;

    void print(std::ostream &output = std::cout) const override;
    [[nodiscard]] ValueDescriptor *evaluate(const SymbolTable &symbolTable) const override;

private:
    ExprNode *target;
    ExprNode *index;
};

class PopExpression final : public ExprNode
{
public:
    PopExpression(Token token, ExprNode *argument);
    ~PopExpression() override;

    void print(std::ostream &output = std::cout) const override;
    [[nodiscard]] ValueDescriptor *evaluate(const SymbolTable &symbolTable) const override;

private:
    ExprNode *argument;
};

class LenExpression final : public ExprNode
{
public:
    LenExpression(Token token, ExprNode *argument);
    ~LenExpression() override;

    void print(std::ostream &output = std::cout) const override;
    [[nodiscard]] ValueDescriptor *evaluate(const SymbolTable &symbolTable) const override;

private:
    ExprNode *argument;
};

class SplitExpression final : public ExprNode

{
public:
    SplitExpression(Token token, ExprNode *argument);
    ~SplitExpression() override;

    void print(std::ostream &output = std::cout) const override;
    [[nodiscard]] ValueDescriptor *evaluate(const SymbolTable &symbolTable) const override;

private:
    ExprNode *argument;
};

class EvaluatedRange
{
public:
    EvaluatedRange(std::int64_t start, std::int64_t stop, std::int64_t step);

    [[nodiscard]] std::int64_t start() const;
    [[nodiscard]] std::int64_t stop() const;
    [[nodiscard]] std::int64_t step() const;

    [[nodiscard]] bool hasIteration() const;
    [[nodiscard]] bool shouldContinue(std::int64_t nextValue) const;

private:
    std::int64_t start_;
    std::int64_t stop_;
    std::int64_t step_;
};

class RangeExpression

{
public:
    explicit RangeExpression(ExprNode *stop);
    RangeExpression(ExprNode *start, ExprNode *stop);
    RangeExpression(ExprNode *start, ExprNode *stop, ExprNode *step);
    ~RangeExpression();

    RangeExpression(const RangeExpression &) = delete;
    RangeExpression &operator=(const RangeExpression &) = delete;

    [[nodiscard]] EvaluatedRange evaluate(const SymbolTable &symbolTable) const;

    void print(std::ostream &output) const;

private:
    ExprNode *startExpression;
    ExprNode *stopExpression;
    ExprNode *stepExpression;
};
#endif // EXPRINTER_EXPR_HPP
