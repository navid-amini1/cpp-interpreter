#include <cctype>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include <cmath>
#include <cstdint>
#include "Tokenizer.hpp"

bool Tokenizer::isDigit(char character)
{
    return std::isdigit(static_cast<unsigned char>(character)) != 0;
}

bool Tokenizer::isIdentifierStart(char character)
{
    return (character >= 'a' && character <= 'z') ||
           (character >= 'A' && character <= 'Z') || character == '_';
}

bool Tokenizer::isIdentifierPart(char character)
{
    return isIdentifierStart(character) || isDigit(character);
}

bool Tokenizer::isDiscardedWhitespace(char character)
{
    return character != '\n' && std::isspace(static_cast<unsigned char>(character)) != 0;
}

bool Tokenizer::getCharacter(char &character)
{
    if (!inputStream.get(character))
        return false;

    if (character == '\n')
    {
        ++lineNumber;
        columnNumber = 1;
        tabInIndentation = false;
    }
    else
    {
        ++columnNumber;
    }
    return true;
}

std::string Tokenizer::readIdentifier(char firstCharacter)
{
    std::string identifier{firstCharacter};
    while (inputStream.peek() != std::char_traits<char>::eof())
    {
        char character = static_cast<char>(inputStream.peek());
        if (!isIdentifierPart(character))
            break;
        getCharacter(character);
        identifier += character;
    }
    return identifier;
}

std::string Tokenizer::readDigits(char firstDigit)
{
    std::string digits{firstDigit};
    while (inputStream.peek() != std::char_traits<char>::eof())
    {
        char character = static_cast<char>(inputStream.peek());
        if (!isDigit(character))
        {
            break;
        }
        getCharacter(character);
        digits += character;
    }
    return digits;
}

void Tokenizer::literalError(const std::string &kind, const Token &token, const std::string &problem)
{
    std::cerr << "Invalid " << kind << " literal at line " << token.lineNumber() << ", column " << token.columnNumber() << ": " << problem << ".\n";
    throw SourceError{};
}

void Tokenizer::readNumber(char firstDigit, Token &token)
{
    std::string text = readDigits(firstDigit);
    bool isDouble = false;

    if (inputStream.peek() == '.')
    {
        char point;
        getCharacter(point);
        if (!isDigit(static_cast<char>(inputStream.peek())))
        {
            literalError("double", token, "'" + text + ".' needs a digit after the decimal point");
        }
        char firstFractionDigit;
        getCharacter(firstFractionDigit);
        text += '.' + readDigits(firstFractionDigit);
        isDouble = true;
    }

    const char next = static_cast<char>(inputStream.peek());
    if (inputStream.peek() != std::char_traits<char>::eof() && (isIdentifierPart(next) || next == '.'))
    {
        literalError("numeric", token, "'" + text + "' cannot be followed directly by '" + next + "'");
    }

    if (isDouble)
    {
        const double value = std::strtod(text.c_str(), nullptr);
        if (std::isinf(value))
        {
            literalError("double", token, text + " too large");
        }
        token.setDoubleValue(value);
        return;
    }

    std::int64_t value = 0;
    for (const char character : text)
    {
        const int digit = character - '0';
        if (value > (std::numeric_limits<std::int64_t>::max() - digit) / 10)
        {
            literalError("integer", token, text + " is outside the range of std::int64_t");
        }
        value = value * 10 + digit;
    }

    token.setIntegerValue(value);
}

std::string Tokenizer::readString(char quote, const Token &token)
{
    std::string text;
    while (true)
    {
        const int next = inputStream.peek();
        if (next == std::char_traits<char>::eof() || next == '\n' || next == '\r')
        {
            literalError("string", token, std::string{"the closing "} + quote + " is missing");
        }

        char character;
        getCharacter(character);
        if (character == quote)
        {
            return text;
        }
        if (character == '\\' || std::isprint(static_cast<unsigned char>(character)) == 0)
        {
            literalError("string", token, "tabs/backslashes/control characters are not allowed");
        }
        text += character;
    }
}

Tokenizer::Tokenizer(std::ifstream &stream) : inputStream{stream} {}

Token Tokenizer::getToken()
{
    if (ungottenToken)
    {
        ungottenToken = false;
        return lastToken;
    }

    while (inputStream.peek() != std::char_traits<char>::eof())
    {
        char character = static_cast<char>(inputStream.peek());

        if (isDiscardedWhitespace(character))
        {
            if (character == '\t' && !lineContainsToken)
            {
                tabInIndentation = true;
            }

            getCharacter(character);
            continue;
        }

        if (character == '\n')
        {
            const auto newlineLine = lineNumber;
            const auto newlineColumn = columnNumber;
            getCharacter(character);

            if (lineContainsToken)
            {
                Token token;
                token.setLocation(newlineLine, newlineColumn);
                token.markAsNewline();
                lineContainsToken = false;
                tokens.push_back(token);
                return lastToken = token;
            }

            continue;
        }

        break;
    }

    if (!lineContainsToken && inputStream.peek() != std::char_traits<char>::eof())
    {
        if (tabInIndentation)
        {
            std::cerr << "Tab in leading indentation at line " << lineNumber << ".\n";
            throw SourceError{};
        }

        const int indentation = static_cast<int>(columnNumber) - 1;

        if (indentation > indentStack.back())
        {
            indentStack.push_back(indentation);
            Token indent;
            indent.setLocation(lineNumber, columnNumber);
            indent.markAsIndent();
            tokens.push_back(indent);
            return lastToken = indent;
        }

        while (indentation < indentStack.back())
        {
            indentStack.pop_back();
            ++pendingDedents;
        }

        if (indentation != indentStack.back())
        {
            std::cerr << "Dedent does not match any outer indentation level at line " << lineNumber << ".\n";
            throw SourceError{};
        }
    }

    if (pendingDedents > 0)
    {
        --pendingDedents;
        Token dedent;
        dedent.setLocation(lineNumber, columnNumber);
        dedent.markAsDedent();
        tokens.push_back(dedent);
        return lastToken = dedent;
    }

    Token token;
    token.setLocation(lineNumber, columnNumber);

    if (inputStream.peek() == std::char_traits<char>::eof())
    {
        if (inputStream.bad())
        {
            std::cerr << "Error while reading the input stream in Tokenizer.\n";
            throw SourceError{};
        }
        if (lineContainsToken)
        {
            std::cerr << "Missing final newline at line " << lineNumber << ".\n";
            throw SourceError{};
        }
        else if (indentStack.size() > 1)
        {
            indentStack.pop_back();
            token.markAsDedent();
        }
        else
        {
            token.markAsEof();
        }
    }
    else
    {
        char character;
        getCharacter(character);

        if (isDigit(character))
        {
            readNumber(character, token);
        }
        else if (character == '.' && isDigit(static_cast<char>(inputStream.peek())))
        {
            literalError("double", token, "a digit must come before the decimal point");
        }

        else if (character == '"' || character == '\'')
        {
            token.setStringValue(readString(character, token));
        }

        else if (character == '/' && inputStream.peek() == '/')
        {
            char secondSlash;
            getCharacter(secondSlash);
            token.setTwoCharacterSymbol("//");
        }

        else if ((character == '=' || character == '!' || character == '<' ||
                  character == '>') &&
                 inputStream.peek() == '=')
        {
            char equalsSign;
            getCharacter(equalsSign);
            token.setTwoCharacterSymbol(std::string{character, equalsSign});
        }
        else if (character == '!')
        {
            std::cerr << "Invalid lone '!' at line " << token.lineNumber()
                      << ", column " << token.columnNumber() << ".\n";
            throw SourceError{};
        }
        else if (character == '=' || character == '+' || character == '-' ||
                 character == '*' || character == '/' || character == '%' ||
                 character == ';' || character == '(' || character == ')' ||
                 character == '{' || character == '}' || character == '<' ||
                 character == '>' || character == ':' || character == ',' ||
                 character == '[' || character == ']')
        {
            token.setSymbol(character);
        }
        else if (isIdentifierStart(character))
        {
            std::string identifier = readIdentifier(character);
            if (identifier == "for")
            {
                token.setKeyword(Keyword::forKeyword);
            }
            else if (identifier == "print")
            {
                token.setKeyword(Keyword::printKeyword);
            }
            else if (identifier == "in")
            {
                token.setKeyword(Keyword::inKeyword);
            }
            else if (identifier == "range")
            {
                token.setKeyword(Keyword::rangeKeyword);
            }
            else if (identifier == "True")
            {
                token.setKeyword(Keyword::trueKeyword);
            }
            else if (identifier == "False")
            {
                token.setKeyword(Keyword::falseKeyword);
            }
            else if (identifier == "str")
            {
                token.setKeyword(Keyword::strKeyword);
            }
            else if (identifier == "if")
            {
                token.setKeyword(Keyword::ifKeyword);
            }
            else if (identifier == "elif")
            {
                token.setKeyword(Keyword::elifKeyword);
            }
            else if (identifier == "else")
            {
                token.setKeyword(Keyword::elseKeyword);
            }
            else if (identifier == "while")
            {
                token.setKeyword(Keyword::whileKeyword);
            }
            else if (identifier == "input")
            {
                token.setKeyword(Keyword::inputKeyword);
            }
            else if (identifier == "int")
            {
                token.setKeyword(Keyword::intKeyword);
            }
            else if (identifier == "float")
            {
                token.setKeyword(Keyword::floatKeyword);
            }
            else if (identifier == "len")
            {
                token.setKeyword(Keyword::lenKeyword);
            }
            else if (identifier == "split")
            {
                token.setKeyword(Keyword::splitKeyword);
            }
            else if (identifier == "append")
            {
                token.setKeyword(Keyword::appendKeyword);
            }
            else if (identifier == "def")
                token.setKeyword(Keyword::defKeyword);
            else if (identifier == "return")
                token.setKeyword(Keyword::returnKeyword);
            else if (identifier == "pop")
            {
                token.setKeyword(Keyword::popKeyword);
            }
            else
            {
                token.setIdentifier(std::move(identifier));
            }
        }
        else
        {
            std::cerr << "Unknown character in input at line " << token.lineNumber()
                      << ", column " << token.columnNumber() << ": '"
                      << character << "'.\n";
            throw SourceError{};
        }

        lineContainsToken = true;
    }

    tokens.push_back(token);
    return lastToken = token;
}

void Tokenizer::ungetToken()
{
    if (ungottenToken)
    {
        std::cerr << "Tokenizer supports only one ungotten token.\n";
        throw SourceError{};
    }
    ungottenToken = true;
}

void Tokenizer::printProcessedTokens(std::ostream &output) const
{
    for (const auto &token : tokens)
    {
        token.print(output);
        output << '\n';
    }
}
