#ifndef ALEXICALANALYZER_TOKENIZER_HPP
#define ALEXICALANALYZER_TOKENIZER_HPP

#include <cstddef>
#include <fstream>
#include <iosfwd>
#include <string>
#include <vector>

#include "Token.hpp"

struct SourceError {};

class Tokenizer
{
public:
    explicit Tokenizer(std::ifstream &inputStream);

    Token getToken();
    void ungetToken();
    void printProcessedTokens(std::ostream &output) const;

private:
    Token lastToken{};
    bool ungottenToken{false};
    std::ifstream &inputStream;
    std::vector<Token> tokens{};
    std::size_t lineNumber{1};
    std::size_t columnNumber{1};
    bool lineContainsToken{false};
    std::vector<int> indentStack{0};
    bool tabInIndentation{false};
    int pendingDedents{0};
    bool getCharacter(char &character);
    std::string readIdentifier(char firstCharacter);
    std::string readDigits(char firstDigit);
    void readNumber(char firstDigit, Token &token);

    std::string readString(char quote, const Token &token);

    static bool isDigit(char character);
    static bool isIdentifierStart(char character);
    static bool isIdentifierPart(char character);
    static bool isDiscardedWhitespace(char character);
    [[noreturn]] static void literalError(const std::string &kind, const Token &token, const std::string &problem);
};

#endif // ALEXICALANALYZER_TOKENIZER_HPP
