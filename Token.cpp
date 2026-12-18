#include <iostream>

#include "Token.hpp"

void Token::print(std::ostream &output) const
{
    if (isNewline())
        output << "NEWLINE";
    else if (isEof())
        output << "EOF";
    else if (isIndent())
        output << "INDENT";
    else if (isDedent())
        output << "DEDENT";
    else if (isForKeyword())
        output << "for";
    else if (isPrintKeyword())
        output << "print";
    else if (isInKeyword())
        output << "in";
    else if (isRangeKeyword())
        output << "range";
    else if (isTrueKeyword())
        output << "True";
    else if (isFalseKeyword())
        output << "False";
    else if (isStrKeyword())
        output << "str";
    else if (isIfKeyword())
        output << "if";
    else if (isElifKeyword())
        output << "elif";
    else if (isElseKeyword())
        output << "else";
    else if (isWhileKeyword())
        output << "while";
    else if (isInputKeyword())
        output << "input";
    else if (isIntKeyword())
        output << "int";
    else if (isFloatKeyword())
        output << "float";
    else if (isLenKeyword())
        output << "len";
    else if (isSplitKeyword())
        output << "split";
    else if (isAppendKeyword())
        output << "append";
    else if (isDefKeyword())
        output << "def";
    else if (isReturnKeyword())
        output << "return";
    else if (isPopKeyword())
        output << "pop";
    else if (isOpenParen())
        output << '(';
    else if (isCloseParen())
        output << ')';
    else if (isAssignmentOperator())
        output << " = ";
    else if (isSemicolon())
        output << ';';
    else if (isMultiplicationOperator())
        output << " * ";
    else if (isAdditionOperator())
        output << " + ";
    else if (isSubtractionOperator())
        output << " - ";
    else if (isModuloOperator())
        output << " % ";
    else if (isDivisionOperator())
        output << " / ";
    else if (isOpenBrace())
        output << '{';
    else if (isCloseBrace())
        output << '}';
    else if (isGreaterThanOperator())
        output << " > ";
    else if (isLessThanOperator())
        output << " < ";
    else if (isColon())
        output << ':';
    else if (isComma())
        output << ',';
    else if (isOpenBracket())
        output << '[';
    else if (isCloseBracket())
        output << ']';
    else if (!twoCharacterSymbol().empty())
        output << ' ' << twoCharacterSymbol() << ' ';
    else if (isIdentifier())
        output << identifier();
    else if (isInteger())
        output << integerValue();
    else if (isDouble())
        output << doubleValue();
    else if (isString() && stringValue().find('"') == std::string::npos)
        output << '"' << stringValue() << '"';
    else if (isString())
        output << '\'' << stringValue() << '\'';
    else
        output << "uninitialized token";
}
