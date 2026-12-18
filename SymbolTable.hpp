#ifndef EXPRINTER_SYMBOLTABLE_HPP
#define EXPRINTER_SYMBOLTABLE_HPP

#include "ValueDescriptor.hpp"
#include <map>
#include <string>

struct FunctionTable;

class SymbolTable

{
public:
    explicit SymbolTable(const FunctionTable &functions) : functions{functions} {}
    const FunctionTable &functions;
    ~SymbolTable();

    SymbolTable(const SymbolTable &) = delete;
    SymbolTable &operator=(const SymbolTable &) = delete;
    SymbolTable(SymbolTable &&) = delete;
    SymbolTable &operator=(SymbolTable &&) = delete;

    void setValueFor(const std::string &variableName, ValueDescriptor *value);
    [[nodiscard]] bool isDefined(const std::string &variableName) const;
    [[nodiscard]] const ValueDescriptor *getValueFor(const std::string &variableName) const;
    [[nodiscard]] ValueDescriptor *getMutableValueFor(const std::string &variableName);

    void print() const;

private:
    std::map<std::string, ValueDescriptor *> values;
};

#endif // EXPRINTER_SYMBOLTABLE_HPP
