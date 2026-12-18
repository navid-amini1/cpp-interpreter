#ifndef ALEXICALANALYZER_TOKEN_HPP
#define ALEXICALANALYZER_TOKEN_HPP

#include <cstddef>
#include <iosfwd>
#include <string>
#include <utility>
#include <cstdint>

enum class Keyword
{
    none,
    forKeyword,
    printKeyword,
    inKeyword,
    rangeKeyword,
    trueKeyword,
    falseKeyword,
    strKeyword,
    ifKeyword,
    elifKeyword,
    elseKeyword,
    whileKeyword,
    inputKeyword,
    intKeyword,
    floatKeyword,
    lenKeyword,
    splitKeyword,
    appendKeyword,
    defKeyword,
    returnKeyword,
    popKeyword
};

class Token
{
public:
    [[nodiscard]] bool isEof() const { return _eof; }
    [[nodiscard]] bool isNewline() const { return _newline; }
    void markAsEof() { _eof = true; }
    void markAsNewline() { _newline = true; }

    [[nodiscard]] bool isIndent() const { return indent; }
    [[nodiscard]] bool isDedent() const { return dedent; }
    void markAsIndent() { indent = true; }
    void markAsDedent() { dedent = true; }

    void setLocation(std::size_t line, std::size_t column)
    {
        _lineNumber = line;
        _columnNumber = column;
    }
    [[nodiscard]] std::size_t lineNumber() const { return _lineNumber; }
    [[nodiscard]] std::size_t columnNumber() const { return _columnNumber; }

    void setSymbol(char symbol) { _symbol = symbol; }
    [[nodiscard]] char symbol() const { return _symbol; }

    [[nodiscard]] bool isOpenParen() const { return _symbol == '('; }
    [[nodiscard]] bool isCloseParen() const { return _symbol == ')'; }
    [[nodiscard]] bool isSemicolon() const { return _symbol == ';'; }
    [[nodiscard]] bool isAssignmentOperator() const { return _symbol == '='; }
    [[nodiscard]] bool isMultiplicationOperator() const { return _symbol == '*'; }
    [[nodiscard]] bool isAdditionOperator() const { return _symbol == '+'; }
    [[nodiscard]] bool isSubtractionOperator() const { return _symbol == '-'; }
    [[nodiscard]] bool isModuloOperator() const { return _symbol == '%'; }
    [[nodiscard]] bool isDivisionOperator() const { return _symbol == '/'; }

    [[nodiscard]] bool isOpenBrace() const { return _symbol == '{'; }
    [[nodiscard]] bool isCloseBrace() const { return _symbol == '}'; }
    [[nodiscard]] bool isGreaterThanOperator() const { return _symbol == '>'; }
    [[nodiscard]] bool isLessThanOperator() const { return _symbol == '<'; }
    [[nodiscard]] bool isColon() const { return _symbol == ':'; }
    [[nodiscard]] bool isComma() const { return _symbol == ','; }
    [[nodiscard]] bool isOpenBracket() const { return _symbol == '['; }
    [[nodiscard]] bool isCloseBracket() const { return _symbol == ']'; }

    void setTwoCharacterSymbol(std::string symbol) { _twoCharacterSymbol = std::move(symbol); }
    [[nodiscard]] const std::string &twoCharacterSymbol() const { return _twoCharacterSymbol; }
    [[nodiscard]] bool isEqualityOperator() const { return _twoCharacterSymbol == "=="; }
    [[nodiscard]] bool isInequalityOperator() const { return _twoCharacterSymbol == "!="; }
    [[nodiscard]] bool isGreaterThanOrEqualOperator() const { return _twoCharacterSymbol == ">="; }
    [[nodiscard]] bool isLessThanOrEqualOperator() const { return _twoCharacterSymbol == "<="; }
    [[nodiscard]] bool isFloorDivisionOperator() const { return _twoCharacterSymbol == "//"; }

    void setIdentifier(std::string identifier) { _identifier = std::move(identifier); }
    [[nodiscard]] bool isIdentifier() const { return !_identifier.empty(); }
    [[nodiscard]] const std::string &identifier() const { return _identifier; }

    void setKeyword(Keyword keyword) { _keyword = keyword; }
    [[nodiscard]] bool isKeyword() const { return _keyword != Keyword::none; }
    [[nodiscard]] bool isForKeyword() const { return _keyword == Keyword::forKeyword; }
    [[nodiscard]] bool isPrintKeyword() const { return _keyword == Keyword::printKeyword; }
    [[nodiscard]] bool isInKeyword() const { return _keyword == Keyword::inKeyword; }
    [[nodiscard]] bool isRangeKeyword() const { return _keyword == Keyword::rangeKeyword; }

    [[nodiscard]] bool isTrueKeyword() const { return _keyword == Keyword::trueKeyword; }
    [[nodiscard]] bool isFalseKeyword() const { return _keyword == Keyword::falseKeyword; }
    [[nodiscard]] bool isStrKeyword() const { return _keyword == Keyword::strKeyword; }
    [[nodiscard]] bool isIfKeyword() const { return _keyword == Keyword::ifKeyword; }
    [[nodiscard]] bool isElifKeyword() const { return _keyword == Keyword::elifKeyword; }
    [[nodiscard]] bool isElseKeyword() const { return _keyword == Keyword::elseKeyword; }
    [[nodiscard]] bool isWhileKeyword() const { return _keyword == Keyword::whileKeyword; }
    [[nodiscard]] bool isInputKeyword() const { return _keyword == Keyword::inputKeyword; }
    [[nodiscard]] bool isIntKeyword() const { return _keyword == Keyword::intKeyword; }
    [[nodiscard]] bool isFloatKeyword() const { return _keyword == Keyword::floatKeyword; }
    [[nodiscard]] bool isLenKeyword() const { return _keyword == Keyword::lenKeyword; }
    [[nodiscard]] bool isSplitKeyword() const { return _keyword == Keyword::splitKeyword; }
    [[nodiscard]] bool isAppendKeyword() const { return _keyword == Keyword::appendKeyword; }
    [[nodiscard]] bool isDefKeyword() const { return _keyword == Keyword::defKeyword; }
    [[nodiscard]] bool isReturnKeyword() const { return _keyword == Keyword::returnKeyword; }
    [[nodiscard]] bool isPopKeyword() const { return _keyword == Keyword::popKeyword; }

    [[nodiscard]] Keyword keyword() const { return _keyword; }

    void setIntegerValue(std::int64_t value)
    {
        _integerValue = value;
        _isInteger = true;
    }
    [[nodiscard]] bool isInteger() const { return _isInteger; }
    [[nodiscard]] std::int64_t integerValue() const { return _integerValue; }

    void setDoubleValue(double value)
    {
        _doubleValue = value;
        _isDouble = true;
    }
    [[nodiscard]] bool isDouble() const { return _isDouble; }
    [[nodiscard]] double doubleValue() const { return _doubleValue; }

    void setStringValue(std::string value)
    {
        _stringValue = std::move(value);
        _isString = true;
    }
    [[nodiscard]] bool isString() const { return _isString; }
    [[nodiscard]] const std::string &stringValue() const { return _stringValue; }

    void print(std::ostream &output) const;

private:
    std::string _identifier{};
    Keyword _keyword{Keyword::none};
    bool _eof{false};
    bool _newline{false};
    bool _isInteger{false};
    char _symbol{'\0'};
    std::string _twoCharacterSymbol{};
    std::int64_t _integerValue{0};
    std::size_t _lineNumber{0};
    std::size_t _columnNumber{0};
    bool indent{false};
    bool dedent{false};
    bool _isDouble{false};
    double _doubleValue{0.0};
    bool _isString{false};
    std::string _stringValue{};
};

#endif // ALEXICALANALYZER_TOKEN_HPP
