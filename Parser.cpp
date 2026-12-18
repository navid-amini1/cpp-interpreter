#include <algorithm>
#include <iostream>
#include <string>

#include "Parser.hpp"

void Parser::die(const std::string &where,
                 const std::string &message,
                 const Token &token) const
{
    std::cerr << where << ": " << message << " at line " << token.lineNumber()
              << ", column " << token.columnNumber() << ". Got: ";
    token.print(std::cerr);
    std::cerr << "\n\nTokens identified up to this point:\n";
    tokenizer.printProcessedTokens(std::cerr);
    throw SourceError{};
}

Token Parser::peek()
{
    Token token = tokenizer.getToken();
    tokenizer.ungetToken();
    return token;
}

Token Parser::expect(bool (Token::*matches)() const, const std::string &description)
{
    Token token = tokenizer.getToken();
    if (!(token.*matches)())
        die("Parser::expect", "expected " + description, token);
    return token;
}

void Parser::program(Program &result)
{
    while (peek().isDefKeyword())
        functionDefinition(result.functions);

    if (peek().isEof())
        die("Parser::program", "expected a top-level statement", peek());
    result.body = statements();
    expect(&Token::isEof, "EOF");
}

void Parser::functionDefinition(FunctionTable &functions)
{
    tokenizer.getToken(); // def
    Token name = expect(&Token::isIdentifier, "a non-reserved function name");
    auto [entry, inserted] = functions.definitions.try_emplace(name.identifier(), name.identifier());
    if (!inserted)
        die("Parser::functionDefinition", "duplicate function '" + name.identifier() + "'", name);

    auto &definition = entry->second;
    auto &parameters = definition.parameters;
    expect(&Token::isOpenParen, "'('");
    if (!peek().isCloseParen())
    {
        while (true)
        {
            Token parameter = expect(&Token::isIdentifier, "a parameter name");
            if (std::find(parameters.begin(), parameters.end(), parameter.identifier()) != parameters.end())
                die("Parser::functionDefinition", "duplicate parameter '" + parameter.identifier() +
                    "' in '" + definition.name + "'", parameter);
            parameters.push_back(parameter.identifier());
            if (!peek().isComma())
                break;
            tokenizer.getToken();
        }
    }
    expect(&Token::isCloseParen, "')'");
    expect(&Token::isColon, "':'");
    insideFunction = true;
    definition.body = suite();
    insideFunction = false;
}

FunctionCallExpr *Parser::functionCall(const Token &name)
{
    expect(&Token::isOpenParen, "'('");
    auto *call = new FunctionCallExpr(name);
    try
    {
        if (!peek().isCloseParen())
        {
            call->addArgument(relExpr());
            while (peek().isComma())
            {
                tokenizer.getToken();
                call->addArgument(relExpr());
            }
        }
        expect(&Token::isCloseParen, "')' after arguments to '" + name.identifier() + "'");
        return call;
    }
    catch (...)
    {
        delete call;
        throw;
    }
}

Statements *Parser::statements()
{
    auto *parsedStatements = new Statements();
    try
    {
        do
        {
            Token first = peek();
            parsedStatements->addStatement(statement());
            if (!first.isForKeyword() && !first.isWhileKeyword() && !first.isIfKeyword())
                expect(&Token::isNewline, "NEWLINE after statement");
        } while (peek().isIdentifier() || peek().isKeyword());
        return parsedStatements;
    }
    catch (...)
    {
        delete parsedStatements;
        throw;
    }
}

Statement *Parser::statement()
{
    Token token = peek();
    if (token.isDefKeyword())
        die("Parser::statement", "definitions must precede all statements at top level", token);
    if (token.isReturnKeyword())
    {
        if (!insideFunction)
            die("Parser::statement", "return outside a function", token);
        tokenizer.getToken();
        return new ReturnStatement(relExpr());
    }
    if (token.isIdentifier())
    {
        tokenizer.getToken();
        if (peek().isOpenParen())
            return new CallStatement(functionCall(token));
        return assignmentStatement(token);
    }
    if (token.isForKeyword())
        return forStatement();
    if (token.isWhileKeyword())
        return whileStatement();
    if (token.isIfKeyword())
        return ifStatement();
    if (token.isPrintKeyword())
        return printStatement();
    if (token.isAppendKeyword())
        return appendStatement();
    die("Parser::statement", "expected a statement", token);
}

Statement *Parser::assignmentStatement(const Token &variable)
{
    ExprNode *index = nullptr;
    try
    {
        if (peek().isOpenBracket())
        {
            tokenizer.getToken();
            index = relExpr();
            expect(&Token::isCloseBracket, "']'");
        }
        expect(&Token::isAssignmentOperator, "'='");
        if (index)
            return new ElementAssignment(variable, index, relExpr());
        return new AssignmentStatement(variable.identifier(), relExpr());
    }
    catch (...)
    {
        delete index;
        throw;
    }
}

PrintStatement *Parser::printStatement()
{
    Token keyword = tokenizer.getToken();
    if (!keyword.isPrintKeyword())
    {
        die("Parser::printStatement", "expected 'print'", keyword);
    }

    return new PrintStatement(relExpr());
}

ForStatement *Parser::forStatement()
{
    Token keyword = tokenizer.getToken();

    if (!keyword.isForKeyword())
    {
        die("Parser::forStatement", "expected 'for'", keyword);
    }

    Token variable = tokenizer.getToken();

    if (!variable.isIdentifier())
    {
        die("Parser::forStatement", "expected a loop variable", variable);
    }

    Token inKeyword = tokenizer.getToken();

    if (!inKeyword.isInKeyword())
    {
        die("Parser::forStatement", "expected 'in'", inKeyword);
    }

    RangeExpression *rangeExpression = range();
    try
    {
        Token colon = tokenizer.getToken();

        if (!colon.isColon())
        {
            die("Parser::forStatement", "expected ':'", colon);
        }

        Statements *body = suite();
        return new ForStatement(variable.identifier(), rangeExpression, body);
    }
    catch (...)
    {
        delete rangeExpression;
        throw;
    }
}

WhileStatement *Parser::whileStatement()
{
    Token keyword = tokenizer.getToken();
    if (!keyword.isWhileKeyword())
    {
        die("Parser::whileStatement", "expected 'while'", keyword);
    }

    ExprNode *condition = relExpr();
    try
    {
        Token colon = tokenizer.getToken();
        if (!colon.isColon())
        {
            die("Parser::whileStatement", "expected ':'", colon);
        }

        Statements *body = suite();
        return new WhileStatement(condition, body);
    }
    catch (...)
    {
        delete condition;
        throw;
    }
}

IfStatement *Parser::ifStatement()
{
    auto *conditional = new IfStatement();
    ExprNode *condition = nullptr;
    try
    {
        do
        {
            tokenizer.getToken(); // if or elif
            condition = relExpr();
            Token colon = tokenizer.getToken();
            if (!colon.isColon())
                die("Parser::ifStatement", "expected ':' after the condition", colon);
            conditional->addClause(condition, suite());
            condition = nullptr;
        } while (peek().isElifKeyword());

        if (peek().isElseKeyword())
        {
            tokenizer.getToken();
            expect(&Token::isColon, "':' after 'else'");
            conditional->setElseSuite(suite());
        }
        return conditional;
    }
    catch (...)
    {
        delete condition;
        delete conditional;
        throw;
    }
}

AppendStatement *Parser::appendStatement()
{
    Token keyword = tokenizer.getToken();
    expect(&Token::isOpenParen, "'(' after 'append'");
    ExprNode *list = relExpr();
    ExprNode *value = nullptr;
    try
    {
        expect(&Token::isComma, "',' between arguments");
        value = relExpr();
        expect(&Token::isCloseParen, "')'");
        return new AppendStatement(keyword, list, value);
    }
    catch (...)
    {
        delete list;
        delete value;
        throw;
    }
}

Statements *Parser::suite()
{
    expect(&Token::isNewline, "NEWLINE after ':'");
    expect(&Token::isIndent, "an indented block");
    Statements *body = statements();
    try
    {
        expect(&Token::isDedent, "DEDENT at the end of the block");
        return body;
    }
    catch (...)
    {
        delete body;
        throw;
    }
}

RangeExpression *Parser::range()
{
    expect(&Token::isRangeKeyword, "'range'");
    expect(&Token::isOpenParen, "'('");
    ExprNode *first = relExpr();
    ExprNode *second = nullptr;
    ExprNode *third = nullptr;
    try
    {
        if (peek().isComma())
        {
            tokenizer.getToken();
            second = relExpr();
            if (peek().isComma())
            {
                tokenizer.getToken();
                third = relExpr();
            }
        }
        expect(&Token::isCloseParen, "')' after range arguments");
        if (third)
            return new RangeExpression(first, second, third);
        if (second)
            return new RangeExpression(first, second);
        return new RangeExpression(first);
    }
    catch (...)
    {
        delete first;
        delete second;
        delete third;
        throw;
    }
}

ExprNode *Parser::relExpr()
{
    // <rel-expr> -> <rel-term> [ <equality-op> <rel-term> ]
    ExprNode *left = relTerm();
    try
    {
        Token token = tokenizer.getToken();

        if (token.isEqualityOperator() || token.isInequalityOperator())
        {
            ExprNode *right = relTerm();
            left = new BinaryExprNode(token, left, right);
            token = tokenizer.getToken();
        }

        tokenizer.ungetToken();
        return left;
    }
    catch (...)
    {
        delete left;
        throw;
    }
}

ExprNode *Parser::relTerm()
{
    // <rel-term> -> <rel-primary> [ <ordering-op> <rel-primary> ]
    ExprNode *left = relPrimary();
    try
    {
        Token token = tokenizer.getToken();

        if (token.isGreaterThanOperator() || token.isGreaterThanOrEqualOperator() || token.isLessThanOperator() || token.isLessThanOrEqualOperator())
        {
            ExprNode *right = relPrimary();
            left = new BinaryExprNode(token, left, right);
            token = tokenizer.getToken();
        }

        tokenizer.ungetToken();
        return left;
    }
    catch (...)
    {
        delete left;
        throw;
    }
}

ExprNode *Parser::relPrimary()
{
    // <rel-primary> -> <arith-expr>
    return arithExpr();
}

ExprNode *Parser::arithExpr()
{
    ExprNode *left = arithTerm();
    try
    {
        Token token = tokenizer.getToken();

        while (token.isAdditionOperator() || token.isSubtractionOperator())
        {
            ExprNode *right = arithTerm();
            left = new BinaryExprNode(token, left, right);
            token = tokenizer.getToken();
        }

        tokenizer.ungetToken();
        return left;
    }
    catch (...)
    {
        delete left;
        throw;
    }
}

ExprNode *Parser::arithTerm()
{

    ExprNode *left = arithPrimary();
    try
    {
        Token token = tokenizer.getToken();

        while (token.isMultiplicationOperator() ||
               token.isDivisionOperator() ||
               token.isFloorDivisionOperator() ||
               token.isModuloOperator())
        {
            ExprNode *right = arithPrimary();
            left = new BinaryExprNode(token, left, right);
            token = tokenizer.getToken();
        }

        tokenizer.ungetToken();
        return left;
    }
    catch (...)
    {
        delete left;
        throw;
    }
}

ExprNode *Parser::arithPrimary()

{
    Token token = tokenizer.getToken();

    if (token.isAdditionOperator() || token.isSubtractionOperator())
    {
        return new UnaryExprNode(token, postfixExpression());
    }

    tokenizer.ungetToken();
    return postfixExpression();
}

ExprNode *Parser::postfixExpression()

{
    ExprNode *atom = arithAtom();
    ExprNode *index = nullptr;
    try
    {
        if (!peek().isOpenBracket())
            return atom;
        Token token = tokenizer.getToken();
        index = relExpr();
        expect(&Token::isCloseBracket, "']'");
        return new SubscriptExpression(token, atom, index);
    }
    catch (...)
    {
        delete atom;
        delete index;
        throw;
    }
}

ExprNode *Parser::arithAtom()
{
    Token token = tokenizer.getToken();

    if (token.isInteger())
    {
        return new IntegerLiteral(token);
    }
    if (token.isDouble())
    {
        return new DoubleLiteral(token);
    }
    if (token.isTrueKeyword() || token.isFalseKeyword())
    {
        return new BooleanLiteral(token);
    }
    if (token.isString())
    {
        return new StringLiteral(token);
    }
    if (token.isIdentifier())
    {
        if (peek().isOpenParen())
            return functionCall(token);
        return new Variable(token);
    }
    if (token.isStrKeyword())
        return new StrConversion(token, argumentInParentheses("str"));

    if (token.isInputKeyword())
    {
        Token openParen = tokenizer.getToken();

        if (!openParen.isOpenParen())
        {
            die("Parser::arithAtom", "expected '(' after 'input'", openParen);
        }

        Token closeParen = tokenizer.getToken();

        if (!closeParen.isCloseParen())
        {
            die("Parser::arithAtom", "input() takes no arguments", closeParen);
        }

        return new InputExpression(token);
    }

    if (token.isIntKeyword())
    {
        return new IntConversion(token, argumentInParentheses("int"));
    }

    if (token.isFloatKeyword())
    {
        return new FloatConversion(token, argumentInParentheses("float"));
    }

    if (token.isOpenBracket())
    {
        auto *list = new ListLiteral(token);
        try
        {
            Token next = tokenizer.getToken();

            if (next.isCloseBracket())
            {
                return list;
            }

            tokenizer.ungetToken();
            list->addElement(relExpr());
            next = tokenizer.getToken();

            while (next.isComma())
            {
                list->addElement(relExpr());
                next = tokenizer.getToken();
            }
            if (!next.isCloseBracket())
            {
                die("Parser::arithAtom", "expected ',' or ']' in the list", next);
            }
            return list;
        }
        catch (...)
        {
            delete list;
            throw;
        }
    }

    if (token.isPopKeyword())
    {
        return new PopExpression(token, argumentInParentheses("pop"));
    }

    if (token.isLenKeyword())
    {
        return new LenExpression(token, argumentInParentheses("len"));
    }

    if (token.isSplitKeyword())
    {
        return new SplitExpression(token, argumentInParentheses("split"));
    }

    if (token.isOpenParen())
    {
        tokenizer.ungetToken();
        return argumentInParentheses("expression");
    }
    die("Parser::arithAtom", "expected an expression", token);
}

ExprNode *Parser::argumentInParentheses(const std::string &name)
{
    expect(&Token::isOpenParen, "'('");
    ExprNode *argument = relExpr();
    try
    {
        expect(&Token::isCloseParen, "')' after " + name);
        return argument;
    }
    catch (...)
    {
        delete argument;
        throw;
    }
}
