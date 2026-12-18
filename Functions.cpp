#include "Functions.hpp"
#include <stdexcept>

FunctionCallExpr::~FunctionCallExpr()
{
    for (auto *argument : arguments)
        delete argument;
}

void FunctionCallExpr::print(std::ostream &output) const
{
    output << token().identifier() << '(';
    for (std::size_t i = 0; i < arguments.size(); ++i)
    {
        if (i != 0)
            output << ", ";
        arguments[i]->print(output);
    }
    output << ')';
}

ValueDescriptor *FunctionCallExpr::evaluate(const SymbolTable &caller) const
{
    const auto &name = token().identifier();
    const auto &definitions = caller.functions.definitions;
    const auto found = definitions.find(name);
    if (found == definitions.end())
        throw std::runtime_error("undefined function '" + name + "'" + where(token()));

    const FunctionDefinition &function = found->second;
    const auto &parameters = function.parameters;
    std::vector<ValueDescriptor *> values(arguments.size(), nullptr);
    try
    {
        for (std::size_t i = 0; i < arguments.size(); ++i)
            values[i] = arguments[i]->evaluate(caller);

        if (values.size() != parameters.size())
            throw std::runtime_error("expected " + std::to_string(parameters.size()) +
                                     " arguments, got " + std::to_string(values.size()));

        SymbolTable locals{caller.functions};
        for (std::size_t i = 0; i < values.size(); ++i)
        {
            locals.setValueFor(parameters[i], values[i]);
            values[i] = nullptr; // The local table now owns this descriptor.
        }

        if (auto *result = function.body->evaluate(locals))
            return result;
        throw std::runtime_error("reached the end without returning a value");
    }
    catch (const std::exception &error)
    {
        for (auto *value : values)
            delete value;
        throw std::runtime_error("in call to '" + name + "'" + where(token()) + ": " + error.what());
    }
}

void CallStatement::print() const
{
    call->print();
    std::cout << '\n';
}

ValueDescriptor *CallStatement::evaluate(SymbolTable &locals) const
{
    delete call->evaluate(locals);
    return nullptr;
}

void ReturnStatement::print() const
{
    std::cout << "return ";
    value->print();
    std::cout << '\n';
}

ValueDescriptor *ReturnStatement::evaluate(SymbolTable &locals) const
{
    return value->evaluate(locals);
}
