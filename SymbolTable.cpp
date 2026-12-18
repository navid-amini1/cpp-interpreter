#include <iostream>
#include <stdexcept>

#include "SymbolTable.hpp"

SymbolTable::~SymbolTable()
{
    for (const auto &[variable, value] : values)
    {
        delete value;
    }
}

void SymbolTable::setValueFor(const std::string &variableName, ValueDescriptor *value)
{
    const auto entry = values.find(variableName);
    if (entry != values.end())
    {
        delete entry->second; // the old value is being replaced
        entry->second = value;
    }
    else
    {
        values[variableName] = value;
    }
}

bool SymbolTable::isDefined(const std::string &variableName) const
{
    return values.contains(variableName);
}

const ValueDescriptor *SymbolTable::getValueFor(const std::string &variableName) const
{
    const auto entry = values.find(variableName);
    if (entry == values.end())
    {
        throw std::runtime_error("use of undefined variable '" + variableName + "'");
    }
    return entry->second;
}

void SymbolTable::print() const
{
    for (const auto &[variable, value] : values)
    {
        std::cout << variable << " = " << value->toString() << '\n';
    }
}

ValueDescriptor *SymbolTable::getMutableValueFor(const std::string &variableName)
{
    const auto entry = values.find(variableName);

    if (entry == values.end())
    {
        throw std::runtime_error("use of undefined variable '" + variableName + "'");
    }

    return entry->second;
}