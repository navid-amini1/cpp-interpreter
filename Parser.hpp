#ifndef EXPRINTER_PARSER_HPP
#define EXPRINTER_PARSER_HPP

#include <string>

#include "Functions.hpp"
#include "Statements.hpp"
#include "Token.hpp"
#include "Tokenizer.hpp"

class Parser
{
public:
    explicit Parser(Tokenizer &tokenizer) : tokenizer{tokenizer} {}

    void program(Program &result);

private:
    bool insideFunction = false;
    void functionDefinition(FunctionTable &functions);
    FunctionCallExpr *functionCall(const Token &name);
    Token peek();
    Token expect(bool (Token::*matches)() const, const std::string &description);
    Statements *statements();
    Statement *statement();
    Statement *assignmentStatement(const Token &variable);

    PrintStatement *printStatement();
    ForStatement *forStatement();
    WhileStatement *whileStatement();
    IfStatement *ifStatement();
    AppendStatement *appendStatement();
    RangeExpression *range();

    Statements *suite();
    ExprNode *relExpr();
    ExprNode *relTerm();
    ExprNode *relPrimary();
    ExprNode *arithExpr();
    ExprNode *arithTerm();
    ExprNode *arithPrimary();
    ExprNode *postfixExpression();
    ExprNode *arithAtom();
    ExprNode *argumentInParentheses(const std::string &name);

    Tokenizer &tokenizer;

    [[noreturn]] void die(const std::string &where, const std::string &message, const Token &token) const;
};

#endif // EXPRINTER_PARSER_HPP
