#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <limits>
#include "Statements.hpp"

static bool conditionIsTrue(const ExprNode *condition, const SymbolTable &symbolTable, const std::string &statementName)
{
    ValueDescriptor *value = condition->evaluate(symbolTable);

    if (value->type() != ValueDescriptor::Type::boolean)
    {
        const auto type = value->typeName();
        delete value;
        throw std::runtime_error(statementName + " condition must be a boolean, not " + type + where(condition->token()));
    }
    const bool result = static_cast<BooleanValueDescriptor *>(value)->value();
    delete value;
    return result;
}

Statements::~Statements()
{
    for (auto *statement : statements)
        delete statement;
}

void Statements::addStatement(Statement *statement)
{
    statements.push_back(statement);
}

void Statements::print() const
{
    for (const auto *statement : statements)
        statement->print();
}

ValueDescriptor *Statements::evaluate(SymbolTable &symbolTable) const
{
    for (const auto *statement : statements)
        if (auto *result = statement->evaluate(symbolTable))
            return result;
    return nullptr;
}

AssignmentStatement::AssignmentStatement(
    std::string variableName,
    ExprNode *expression)
    : variableName{std::move(variableName)}, expression{expression} {}

AssignmentStatement::~AssignmentStatement()
{
    delete expression;
}

ValueDescriptor *AssignmentStatement::evaluate(SymbolTable &symbolTable) const
{
    symbolTable.setValueFor(variableName, expression->evaluate(symbolTable));
    return nullptr;
}

void AssignmentStatement::print() const
{
    printInline();
    std::cout << '\n';
}

void AssignmentStatement::printInline() const
{
    std::cout << variableName << " = ";
    expression->print();
}

PrintStatement::PrintStatement(ExprNode *expression) : expression{expression} {}

PrintStatement::~PrintStatement()
{
    delete expression;
}

ValueDescriptor *PrintStatement::evaluate(SymbolTable &symbolTable) const
{
    ValueDescriptor *value = expression->evaluate(symbolTable);
    std::cout << value->toString() << '\n';
    delete value;
    return nullptr;
}

void PrintStatement::print() const
{
    std::cout << "print ";
    expression->print();
    std::cout << '\n';
}

ForStatement::ForStatement(std::string loopVariable, RangeExpression *rangeExpression, Statements *body) : loopVariable{std::move(loopVariable)}, rangeExpression{rangeExpression}, body{body} {}

ForStatement::~ForStatement()
{
    delete rangeExpression;
    delete body;
}

ValueDescriptor *ForStatement::evaluate(SymbolTable &symbolTable) const
{
    const EvaluatedRange values = rangeExpression->evaluate(symbolTable);
    if (!values.hasIteration())
    {
        return nullptr;
    }

    std::int64_t nextValue = values.start();

    while (values.shouldContinue(nextValue))
    {
        symbolTable.setValueFor(loopVariable, new IntegerValueDescriptor(nextValue));
        if (auto *result = body->evaluate(symbolTable))
            return result;

        if (values.step() > 0 && nextValue > std::numeric_limits<std::int64_t>::max() - values.step())
        {
            return nullptr;
        }
        if (values.step() < 0 && nextValue < std::numeric_limits<std::int64_t>::min() - values.step())
        {
            return nullptr;
        }
        nextValue += values.step();
    }
    return nullptr;
}

void ForStatement::print() const
{
    std::cout << "for " << loopVariable << " in ";
    rangeExpression->print(std::cout);
    std::cout << ":\n";
    body->print();
}

WhileStatement::WhileStatement(ExprNode *condition, Statements *body) : condition{condition}, body{body} {}

WhileStatement::~WhileStatement()
{
    delete condition;
    delete body;
}

ValueDescriptor *WhileStatement::evaluate(SymbolTable &symbolTable) const
{
    while (conditionIsTrue(condition, symbolTable, "while")) // evaluated again before every pass
    {
        if (auto *result = body->evaluate(symbolTable))
            return result;
    }
    return nullptr;
}

void WhileStatement::print() const

{
    std::cout << "while ";
    condition->print();
    std::cout << ":\n";
    body->print();
}

IfStatement::~IfStatement()
{
    for (auto *condition : conditions)
    {
        delete condition;
    }
    for (auto *suite : suites)
    {
        delete suite;
    }
    delete elseSuite;
}

void IfStatement::addClause(ExprNode *condition, Statements *suite)
{
    conditions.push_back(condition);
    suites.push_back(suite);
}

void IfStatement::setElseSuite(Statements *suite)
{
    elseSuite = suite;
}

ValueDescriptor *IfStatement::evaluate(SymbolTable &symbolTable) const
{
    for (std::size_t i = 0; i < conditions.size(); ++i)

    {
        const std::string clause = i == 0 ? "if" : "elif";
        if (conditionIsTrue(conditions[i], symbolTable, clause))
        {
            return suites[i]->evaluate(symbolTable);
        }
    }

    if (elseSuite != nullptr)

    {
        return elseSuite->evaluate(symbolTable);
    }
    return nullptr;
}

void IfStatement::print() const
{
    for (std::size_t i = 0; i < conditions.size(); ++i)

    {
        std::cout << (i == 0 ? "if " : "elif ");
        conditions[i]->print();
        std::cout << ":\n";
        suites[i]->print();
    }

    if (elseSuite != nullptr)

    {
        std::cout << "else:\n";
        elseSuite->print();
    }
}

ElementAssignment::ElementAssignment(Token variable, ExprNode *index, ExprNode *expression) : variable{std::move(variable)}, index{index}, expression{expression} {}

ElementAssignment::~ElementAssignment()
{
    delete index;
    delete expression;
}

void ElementAssignment::print() const

{
    std::cout << variable.identifier() << '[';

    index->print();
    std::cout << "] = ";

    expression->print();
    std::cout << '\n';
}

ValueDescriptor *ElementAssignment::evaluate(SymbolTable &symbolTable) const
{
    const std::string &name = variable.identifier();

    if (!symbolTable.isDefined(name))
    {
        throw std::runtime_error("use of undefined variable '" + name + "'" + where(variable));
    }

    ValueDescriptor *target = symbolTable.getMutableValueFor(name);

    if (target->type() == ValueDescriptor::Type::string)
    {
        throw std::runtime_error("cannot assign to a character of a string" + where(variable));
    }

    if (target->type() != ValueDescriptor::Type::list)

    {
        throw std::runtime_error("element assignment needs a list, not " + target->typeName() + where(variable));
    }

    ListObject *object = static_cast<ListValueDescriptor *>(target)->object();

    const std::int64_t position = evaluateIndex(index, symbolTable);
    checkIndex(position, object->size(), index->token());

    ValueDescriptor *value = expression->evaluate(symbolTable);

    if (position >= static_cast<std::int64_t>(object->size()))
    {
        delete value;
        throw std::runtime_error("index " + std::to_string(position) + " is out of range for length " + std::to_string(object->size()) + where(index->token()));
    }

    const std::string problem = object->elementProblem(*value);

    if (!problem.empty())

    {
        delete value;
        throw std::runtime_error("element assignment: " + problem + where(variable));
    }

    object->setElement(static_cast<std::size_t>(position), value);
    return nullptr;
}

AppendStatement::AppendStatement(Token keyword, ExprNode *listExpression, ExprNode *valueExpression) : keyword{std::move(keyword)}, listExpression{listExpression}, valueExpression{valueExpression} {}

AppendStatement::~AppendStatement()
{
    delete listExpression;

    delete valueExpression;
}

void AppendStatement::print() const
{
    std::cout << "append(";

    listExpression->print();
    std::cout << ", ";

    valueExpression->print();
    std::cout << ")\n";
}

ValueDescriptor *AppendStatement::evaluate(SymbolTable &symbolTable) const
{
    ValueDescriptor *list = listExpression->evaluate(symbolTable);
    ValueDescriptor *value = nullptr;
    try
    {
        if (list->type() != ValueDescriptor::Type::list)
            throw std::runtime_error("append() needs a list, not " + list->typeName() + where(keyword));

        ListObject *object = static_cast<ListValueDescriptor *>(list)->object();
        value = valueExpression->evaluate(symbolTable);
        const std::string problem = object->elementProblem(*value);
        if (!problem.empty())
            throw std::runtime_error("append(): " + problem + where(keyword));
        object->append(value);
    }
    catch (...)
    {
        delete list;
        delete value;
        throw;
    }
    delete list;
    return nullptr;
}
