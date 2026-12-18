#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include "Expr.hpp"
#include <limits>
#include <cctype>
#include <cmath>
#include <cstdlib>

static bool isNumeric(const ValueDescriptor &value)
{
    return value.type() == ValueDescriptor::Type::integer || value.type() == ValueDescriptor::Type::doubleValue;
}

static std::int64_t integerOf(const ValueDescriptor &value)
{
    return static_cast<const IntegerValueDescriptor &>(value).value();
}

static double doubleOf(const ValueDescriptor &value)
{
    if (value.type() == ValueDescriptor::Type::integer)
    {
        return static_cast<double>(integerOf(value)); // promotion: an integer used as a double
    }
    return static_cast<const DoubleValueDescriptor &>(value).value();
}

static bool booleanOf(const ValueDescriptor &value)
{
    return static_cast<const BooleanValueDescriptor &>(value).value();
}

static const std::string &stringOf(const ValueDescriptor &value)
{
    return static_cast<const StringValueDescriptor &>(value).value();
}

std::string where(const Token &token)
{
    return " at line " + std::to_string(token.lineNumber()) + ", column " + std::to_string(token.columnNumber());
}

static std::string operatorText(const Token &token)
{
    if (!token.twoCharacterSymbol().empty())
    {
        return token.twoCharacterSymbol();
    }
    return std::string(1, token.symbol());
}

ExprNode::ExprNode(Token token) : expressionToken{std::move(token)} {}

const Token &ExprNode::token() const
{
    return expressionToken;
}

BinaryExprNode::BinaryExprNode(Token token, ExprNode *left, ExprNode *right)
    : ExprNode{std::move(token)},
      leftOperand{left},
      rightOperand{right} {}

BinaryExprNode::~BinaryExprNode()
{
    delete leftOperand;
    delete rightOperand;
}

static std::runtime_error typeError(const Token &op, const ValueDescriptor &left, const ValueDescriptor &right)
{
    return std::runtime_error("unsupported operand types for '" + operatorText(op) + "': " + left.typeName() + " and " + right.typeName() + where(op));
}

static std::int64_t floorDivide(std::int64_t left, std::int64_t right)
{
    std::int64_t quotient = left / right;
    if (left % right != 0 && (left < 0) != (right < 0))
    {
        --quotient;
    }
    return quotient;
}

static std::int64_t floorRemainder(std::int64_t left, std::int64_t right)
{
    std::int64_t remainder = left % right;
    if (remainder != 0 && (remainder < 0) != (right < 0))
    {
        remainder += right;
    }
    return remainder;
}

static bool valuesAreEqual(const ValueDescriptor &left, const ValueDescriptor &right)
{
    if (isNumeric(left) && isNumeric(right))
    {
        if (left.type() == ValueDescriptor::Type::integer && right.type() == ValueDescriptor::Type::integer)
        {
            return integerOf(left) == integerOf(right);
        }
        return doubleOf(left) == doubleOf(right);
    }

    if (left.type() != right.type())
    {
        return false;
    }

    if (left.type() == ValueDescriptor::Type::boolean)
    {
        return booleanOf(left) == booleanOf(right);
    }

    if (left.type() == ValueDescriptor::Type::list)
    {
        const ListObject *a = static_cast<const ListValueDescriptor &>(left).object();
        const ListObject *b = static_cast<const ListValueDescriptor &>(right).object();

        if (a->size() != b->size())
        {
            return false;
        }

        for (std::size_t i = 0; i < a->size(); ++i)

        {
            if (!valuesAreEqual(*a->elementAt(i), *b->elementAt(i)))
            {
                return false;
            }
        }
        return true;
    }
    return stringOf(left) == stringOf(right);
}

static int compareValues(const Token &op, const ValueDescriptor &left, const ValueDescriptor &right)
{
    if (left.type() == ValueDescriptor::Type::integer && right.type() == ValueDescriptor::Type::integer)
    {
        if (integerOf(left) < integerOf(right))
        {
            return -1;
        }
        if (integerOf(left) > integerOf(right))
        {
            return 1;
        }
        return 0;
    }
    if (isNumeric(left) && isNumeric(right))
    {
        if (doubleOf(left) < doubleOf(right))
        {
            return -1;
        }
        if (doubleOf(left) > doubleOf(right))
        {
            return 1;
        }
        return 0;
    }
    if (left.type() == ValueDescriptor::Type::string && right.type() == ValueDescriptor::Type::string)
    {
        return stringOf(left).compare(stringOf(right)); // ASCII order
    }
    throw typeError(op, left, right);
}

static bool isOrdered(const Token &op, int comparison)
{
    if (op.isLessThanOperator())
    {
        return comparison < 0;
    }
    if (op.isLessThanOrEqualOperator())
    {
        return comparison <= 0;
    }
    if (op.isGreaterThanOperator())
    {
        return comparison > 0;
    }
    return comparison >= 0;
}

static ValueDescriptor *applyBinaryOperator(const Token &op, const ValueDescriptor &left, const ValueDescriptor &right)
{
    const bool bothIntegers = left.type() == ValueDescriptor::Type::integer && right.type() == ValueDescriptor::Type::integer;
    const bool bothNumbers = isNumeric(left) && isNumeric(right);
    const bool bothStrings = left.type() == ValueDescriptor::Type::string && right.type() == ValueDescriptor::Type::string;

    if (op.isEqualityOperator())
    {
        return new BooleanValueDescriptor(valuesAreEqual(left, right));
    }
    if (op.isInequalityOperator())
    {
        return new BooleanValueDescriptor(!valuesAreEqual(left, right));
    }
    if (op.isLessThanOperator() || op.isLessThanOrEqualOperator() || op.isGreaterThanOperator() ||
        op.isGreaterThanOrEqualOperator())
    {
        return new BooleanValueDescriptor(isOrdered(op, compareValues(op, left, right)));
    }
    if (op.isAdditionOperator() && bothStrings)
    {
        return new StringValueDescriptor(stringOf(left) + stringOf(right));
    }
    if (op.isAdditionOperator() || op.isSubtractionOperator() || op.isMultiplicationOperator())
    {
        if (!bothNumbers)
        {
            throw typeError(op, left, right);
        }
        if (bothIntegers)
        {
            const std::int64_t a = integerOf(left);
            const std::int64_t b = integerOf(right);
            std::int64_t result;
            bool overflow;
            if (op.isAdditionOperator())
                overflow = __builtin_add_overflow(a, b, &result);
            else if (op.isSubtractionOperator())
                overflow = __builtin_sub_overflow(a, b, &result);
            else
                overflow = __builtin_mul_overflow(a, b, &result);
            if (overflow)
                throw std::runtime_error("integer overflow in '" + operatorText(op) + "'" + where(op));
            return new IntegerValueDescriptor(result);
        }
        const double a = doubleOf(left);
        const double b = doubleOf(right);
        if (op.isAdditionOperator())
        {
            return new DoubleValueDescriptor(a + b);
        }
        if (op.isSubtractionOperator())
        {
            return new DoubleValueDescriptor(a - b);
        }
        return new DoubleValueDescriptor(a * b);
    }
    if (op.isDivisionOperator())
    {
        if (!bothNumbers)
        {
            throw typeError(op, left, right);
        }
        if (doubleOf(right) == 0.0)
        {
            throw std::runtime_error("division by zero" + where(op));
        }
        return new DoubleValueDescriptor(doubleOf(left) / doubleOf(right));
    }
    if (op.isFloorDivisionOperator() || op.isModuloOperator())
    {
        if (!bothIntegers)
        {
            throw typeError(op, left, right);
        }
        if (integerOf(right) == 0)
        {
            if (op.isFloorDivisionOperator())
            {
                throw std::runtime_error("integer division by zero" + where(op));
            }
            throw std::runtime_error("modulo by zero" + where(op));
        }
        if (integerOf(left) == std::numeric_limits<std::int64_t>::min() && integerOf(right) == -1)
        {
            if (op.isModuloOperator())
            {
                return new IntegerValueDescriptor(0); // any integer % -1 is 0
            }

            throw std::runtime_error("integer overflow in '//'" + where(op)); // the answer is one more than the largest int64
        }

        if (op.isFloorDivisionOperator())

        {
            return new IntegerValueDescriptor(floorDivide(integerOf(left), integerOf(right)));
        }

        return new IntegerValueDescriptor(floorRemainder(integerOf(left), integerOf(right)));
    }

    throw std::logic_error("unsupported infix operator");
}

ValueDescriptor *BinaryExprNode::evaluate(const SymbolTable &symbolTable) const
{

    ValueDescriptor *left = leftOperand->evaluate(symbolTable);
    ValueDescriptor *right = nullptr;
    try
    {
        right = rightOperand->evaluate(symbolTable);
        auto *result = applyBinaryOperator(token(), *left, *right);
        delete left;
        delete right;
        return result;
    }
    catch (...)
    {
        delete left;
        delete right;
        throw;
    }
}

void BinaryExprNode::print(std::ostream &output) const
{
    output << '(';
    leftOperand->print(output);
    token().print(output);
    rightOperand->print(output);
    output << ')';
}

UnaryExprNode::UnaryExprNode(Token token, ExprNode *operand) : ExprNode{std::move(token)}, expression{operand} {}

UnaryExprNode::~UnaryExprNode()
{
    delete expression;
}

ValueDescriptor *UnaryExprNode::evaluate(const SymbolTable &symbolTable) const
{

    ValueDescriptor *value = expression->evaluate(symbolTable);
    const bool negate = token().isSubtractionOperator();
    if (value->type() == ValueDescriptor::Type::integer)
    {
        const std::int64_t number = integerOf(*value);
        delete value;
        if (negate && number == std::numeric_limits<std::int64_t>::min())
            throw std::runtime_error("integer overflow in unary '-'" + where(token()));
        return new IntegerValueDescriptor(negate ? -number : number);
    }
    if (value->type() == ValueDescriptor::Type::doubleValue)
    {
        const double number = doubleOf(*value);
        delete value;
        return new DoubleValueDescriptor(negate ? -number : number);
    }
    const auto type = value->typeName();
    delete value;
    throw std::runtime_error("unsupported operand type for unary '" + operatorText(token()) + "': " + type + where(token()));
}

void UnaryExprNode::print(std::ostream &output) const
{
    output << token().symbol();
    expression->print(output);
}

IntegerLiteral::IntegerLiteral(Token token) : ExprNode{std::move(token)} {}

void IntegerLiteral::print(std::ostream &output) const
{
    token().print(output);
}

ValueDescriptor *IntegerLiteral::evaluate(const SymbolTable &) const
{
    return new IntegerValueDescriptor(token().integerValue());
}

DoubleLiteral::DoubleLiteral(Token token) : ExprNode{std::move(token)} {}

void DoubleLiteral::print(std::ostream &output) const
{
    token().print(output);
}

ValueDescriptor *DoubleLiteral::evaluate(const SymbolTable &) const
{
    return new DoubleValueDescriptor(token().doubleValue());
}

BooleanLiteral::BooleanLiteral(Token token) : ExprNode{std::move(token)} {}

void BooleanLiteral::print(std::ostream &output) const
{
    token().print(output);
}

ValueDescriptor *BooleanLiteral::evaluate(const SymbolTable &) const
{
    return new BooleanValueDescriptor(token().isTrueKeyword());
}

StringLiteral::StringLiteral(Token token) : ExprNode{std::move(token)} {}

void StringLiteral::print(std::ostream &output) const
{
    token().print(output);
}

ValueDescriptor *StringLiteral::evaluate(const SymbolTable &) const
{
    return new StringValueDescriptor(token().stringValue());
}

Variable::Variable(Token token) : ExprNode{std::move(token)} {}

void Variable::print(std::ostream &output) const
{
    token().print(output);
}

ValueDescriptor *Variable::evaluate(const SymbolTable &symbolTable) const
{
    if (!symbolTable.isDefined(token().identifier()))
    {
        throw std::runtime_error("use of undefined variable '" + token().identifier() + "'" + where(token()));
    }
    return symbolTable.getValueFor(token().identifier())->clone(); // the table keeps its own
}

StrConversion::StrConversion(Token token, ExprNode *argument) : ExprNode{std::move(token)}, argument{argument} {}

StrConversion::~StrConversion()
{
    delete argument;
}

void StrConversion::print(std::ostream &output) const

{
    output << "str(";
    argument->print(output);
    output << ')';
}

ValueDescriptor *StrConversion::evaluate(const SymbolTable &symbolTable) const

{
    ValueDescriptor *value = argument->evaluate(symbolTable);
    ValueDescriptor *text = new StringValueDescriptor(value->toString());

    delete value;
    return text;
}

InputExpression::InputExpression(Token token) : ExprNode{std::move(token)} {}

void InputExpression::print(std::ostream &output) const

{
    output << "input()";
}

ValueDescriptor *InputExpression::evaluate(const SymbolTable &) const

{
    std::string line;

    if (!std::getline(std::cin, line))
    {
        throw std::runtime_error("input() reached the end of input" + where(token()));
    }
    if (!line.empty() && line.back() == '\r')
    {
        line.pop_back();
    }

    return new StringValueDescriptor(line);
}

static bool allDigits(const std::string &text)
{
    if (text.empty())
    {
        return false;
    }
    for (const char character : text)
    {
        if (std::isdigit(static_cast<unsigned char>(character)) == 0)
        {
            return false;
        }
    }
    return true;
}

static bool isIntegerText(const std::string &text)
{
    if (!text.empty() && (text[0] == '+' || text[0] == '-'))
    {
        return allDigits(text.substr(1));
    }
    return allDigits(text);
}

static bool isDoubleText(const std::string &text)
{
    const std::size_t point = text.find('.');
    if (point == std::string::npos)
    {
        return isIntegerText(text);
    }
    return isIntegerText(text.substr(0, point)) && allDigits(text.substr(point + 1));
}

IntConversion::IntConversion(Token token, ExprNode *argument) : ExprNode{std::move(token)}, argument{argument} {}

IntConversion::~IntConversion()
{
    delete argument;
}

void IntConversion::print(std::ostream &output) const
{
    output << "int(";
    argument->print(output);
    output << ')';
}

FloatConversion::FloatConversion(Token token, ExprNode *argument) : ExprNode{std::move(token)}, argument{argument} {}

FloatConversion::~FloatConversion()
{
    delete argument;
}

void FloatConversion::print(std::ostream &output) const
{
    output << "float(";
    argument->print(output);
    output << ')';
}

ValueDescriptor *FloatConversion::evaluate(const SymbolTable &symbolTable) const
{
    ValueDescriptor *value = argument->evaluate(symbolTable);

    if (value->type() == ValueDescriptor::Type::doubleValue)
    {
        return value;
    }

    if (value->type() == ValueDescriptor::Type::integer)
    {
        const double number = doubleOf(*value);
        delete value;
        return new DoubleValueDescriptor(number);
    }

    if (value->type() != ValueDescriptor::Type::string)

    {
        const std::string message = "float() cannot convert a " + value->typeName() + where(token());
        delete value;
        throw std::runtime_error(message);
    }

    const std::string text = stringOf(*value);
    delete value;

    if (!isDoubleText(text))
    {
        throw std::runtime_error("float() cannot convert '" + text + "'" + where(token()));
    }

    const double number = std::strtod(text.c_str(), nullptr);

    if (!std::isfinite(number))

    {
        throw std::runtime_error("float() value '" + text + "' is too large for a double" + where(token()));
    }
    return new DoubleValueDescriptor(number);
}

ValueDescriptor *IntConversion::evaluate(const SymbolTable &symbolTable) const

{
    ValueDescriptor *value = argument->evaluate(symbolTable);
    if (value->type() == ValueDescriptor::Type::integer)
    {
        return value;
    }

    if (value->type() != ValueDescriptor::Type::string)
    {
        const std::string message = "int() cannot convert a " + value->typeName() + where(token());
        delete value;
        throw std::runtime_error(message);
    }

    const std::string text = stringOf(*value);

    delete value;

    if (!isIntegerText(text))

    {
        throw std::runtime_error("int() cannot convert '" + text + "'" + where(token()));
    }

    try

    {
        return new IntegerValueDescriptor(std::stoll(text));
    }
    catch (const std::out_of_range &)
    {
        throw std::runtime_error("int() value '" + text + "' is outside the range of std::int64_t" + where(token()));
    }
}

ListLiteral::ListLiteral(Token token) : ExprNode{std::move(token)} {}

ListLiteral::~ListLiteral()
{
    for (auto *element : elements)
    {
        delete element;
    }
}

void ListLiteral::addElement(ExprNode *element)
{
    elements.push_back(element);
}

void ListLiteral::print(std::ostream &output) const
{
    output << '[';
    for (std::size_t i = 0; i < elements.size(); ++i)
    {
        if (i > 0)
        {
            output << ", ";
        }
        elements[i]->print(output);
    }
    output << ']';
}

ValueDescriptor *ListLiteral::evaluate(const SymbolTable &symbolTable) const
{
    auto *object = new ListObject();
    auto *list = new ListValueDescriptor(object);
    try
    {
        for (const auto *element : elements)
        {
            ValueDescriptor *value = element->evaluate(symbolTable);
            const std::string problem = object->elementProblem(*value);

            if (!problem.empty())

            {
                delete value;
                throw std::runtime_error("list literal: " + problem + where(element->token()));
            }

            object->append(value);
        }
        return list;
    }
    catch (...)
    {
        delete list;
        throw;
    }
}

std::int64_t evaluateIndex(const ExprNode *index, const SymbolTable &symbolTable)
{
    ValueDescriptor *value = index->evaluate(symbolTable);

    if (value->type() != ValueDescriptor::Type::integer)

    {
        const std::string message = "index must be an integer, not " + value->typeName() + where(index->token());
        delete value;

        throw std::runtime_error(message);
    }

    const std::int64_t number = integerOf(*value);
    delete value;
    return number;
}

void checkIndex(std::int64_t index, std::size_t length, const Token &token)
{
    if (index < 0 || index >= static_cast<std::int64_t>(length))

    {
        throw std::runtime_error("index " + std::to_string(index) + " is out of range for length " + std::to_string(length) + where(token));
    }
}

SubscriptExpression::SubscriptExpression(Token token, ExprNode *target, ExprNode *index) : ExprNode{std::move(token)}, target{target}, index{index} {}

SubscriptExpression::~SubscriptExpression()
{
    delete target;
    delete index;
}

void SubscriptExpression::print(std::ostream &output) const

{
    target->print(output);
    output << '[';

    index->print(output);
    output << ']';
}

ValueDescriptor *SubscriptExpression::evaluate(const SymbolTable &symbolTable) const
{
    ValueDescriptor *value = target->evaluate(symbolTable);
    try
    {
        if (value->type() != ValueDescriptor::Type::string && value->type() != ValueDescriptor::Type::list)
            throw std::runtime_error("subscript needs a string or a list, not " + value->typeName() + where(token()));

        const std::int64_t position = evaluateIndex(index, symbolTable);
        ValueDescriptor *result;
        if (value->type() == ValueDescriptor::Type::string)
        {
            const std::string &text = stringOf(*value);
            checkIndex(position, text.size(), index->token());
            result = new StringValueDescriptor(std::string(1, text[position]));
        }
        else
        {
            const ListObject *object = static_cast<ListValueDescriptor *>(value)->object();
            checkIndex(position, object->size(), index->token());
            result = object->cloneElementAt(static_cast<std::size_t>(position));
        }
        delete value;
        return result;
    }
    catch (...)
    {
        delete value;
        throw;
    }
}

PopExpression::PopExpression(Token token, ExprNode *argument) : ExprNode{std::move(token)}, argument{argument} {}

PopExpression::~PopExpression()
{
    delete argument;
}

void PopExpression::print(std::ostream &output) const
{
    output << "pop(";
    argument->print(output);
    output << ')';
}

ValueDescriptor *PopExpression::evaluate(const SymbolTable &symbolTable) const
{
    ValueDescriptor *value = argument->evaluate(symbolTable);

    if (value->type() != ValueDescriptor::Type::list)
    {
        const std::string message = "pop() needs a list, not " + value->typeName() + where(token());
        delete value;
        throw std::runtime_error(message);
    }

    ListObject *object = static_cast<ListValueDescriptor *>(value)->object();

    if (object->size() == 0)
    {
        delete value;
        throw std::runtime_error("pop() from an empty list" + where(token()));
    }

    ValueDescriptor *last = object->pop();
    delete value;
    return last;
}

LenExpression::LenExpression(Token token, ExprNode *argument) : ExprNode{std::move(token)}, argument{argument} {}

LenExpression::~LenExpression()
{
    delete argument;
}

void LenExpression::print(std::ostream &output) const
{
    output << "len(";
    argument->print(output);
    output << ')';
}

ValueDescriptor *LenExpression::evaluate(const SymbolTable &symbolTable) const
{
    ValueDescriptor *value = argument->evaluate(symbolTable);
    std::size_t length = 0;
    if (value->type() == ValueDescriptor::Type::string)
    {
        length = stringOf(*value).size();
    }
    else if (value->type() == ValueDescriptor::Type::list)

    {
        length = static_cast<ListValueDescriptor *>(value)->object()->size();
    }

    else
    {
        const std::string message = "len() needs a string or a list, not " + value->typeName() + where(token());
        delete value;
        throw std::runtime_error(message);
    }

    delete value;

    return new IntegerValueDescriptor(static_cast<std::int64_t>(length));
}

SplitExpression::SplitExpression(Token token, ExprNode *argument) : ExprNode{std::move(token)}, argument{argument} {}

SplitExpression::~SplitExpression()
{
    delete argument;
}

void SplitExpression::print(std::ostream &output) const

{
    output << "split(";
    argument->print(output);
    output << ')';
}

ValueDescriptor *SplitExpression::evaluate(const SymbolTable &symbolTable) const
{
    ValueDescriptor *value = argument->evaluate(symbolTable);
    if (value->type() != ValueDescriptor::Type::string)
    {
        const std::string message = "split() needs a string, not " + value->typeName() + where(token());
        delete value;
        throw std::runtime_error(message);
    }

    const std::string text = stringOf(*value);
    delete value;

    auto *object = new ListObject(ListElementType::string);
    std::string field;

    for (const char character : text)
    {
        if (character == ' ' || character == '\t')
        {
            if (!field.empty())
            {
                object->append(new StringValueDescriptor(field));
                field.clear();
            }
        }
        else
        {
            field += character;
        }
    }
    if (!field.empty())

    {
        object->append(new StringValueDescriptor(field));
    }

    return new ListValueDescriptor(object);
}

EvaluatedRange::EvaluatedRange(std::int64_t start, std::int64_t stop, std::int64_t step) : start_{start}, stop_{stop}, step_{step}
{
    if (step_ == 0)
    {
        throw std::runtime_error("range() step must not be zero");
    }
}

std::int64_t EvaluatedRange::start() const
{
    return start_;
}

std::int64_t EvaluatedRange::stop() const
{
    return stop_;
}

std::int64_t EvaluatedRange::step() const
{
    return step_;
}

bool EvaluatedRange::hasIteration() const
{
    if (step_ > 0)
    {
        return start_ < stop_;
    }

    return start_ > stop_;
}

bool EvaluatedRange::shouldContinue(std::int64_t nextValue) const
{
    if (step_ > 0)
    {
        return nextValue < stop_;
    }

    return nextValue > stop_;
}

RangeExpression::~RangeExpression()
{
    delete startExpression;
    delete stopExpression;
    delete stepExpression;
}

void RangeExpression::print(std::ostream &output) const
{
    output << "range(";
    if (startExpression != nullptr)
    {
        startExpression->print(output);
        output << ", ";
    }
    stopExpression->print(output);
    if (stepExpression != nullptr)
    {
        output << ", ";
        stepExpression->print(output);
    }
    output << ")";
}

RangeExpression::RangeExpression(ExprNode *stop)
{
    startExpression = nullptr;
    stopExpression = stop;
    stepExpression = nullptr;
}

RangeExpression::RangeExpression(ExprNode *start, ExprNode *stop)
{
    startExpression = start;
    stopExpression = stop;
    stepExpression = nullptr;
}

RangeExpression::RangeExpression(ExprNode *start, ExprNode *stop, ExprNode *step)
{
    startExpression = start;
    stopExpression = stop;
    stepExpression = step;
}

static std::int64_t integerArgument(const ExprNode *argument, const SymbolTable &symbolTable)
{
    ValueDescriptor *value = argument->evaluate(symbolTable);
    if (value->type() != ValueDescriptor::Type::integer)
    {
        const std::string message = "range have to be integers, not " + value->typeName() + where(argument->token());
        delete value;
        throw std::runtime_error(message);
    }
    const std::int64_t number = integerOf(*value);
    delete value;
    return number;
}

EvaluatedRange RangeExpression::evaluate(const SymbolTable &symbolTable) const
{
    std::int64_t start = 0;
    std::int64_t step = 1;

    if (startExpression != nullptr)
    {
        start = integerArgument(startExpression, symbolTable);
    }

    const std::int64_t stop = integerArgument(stopExpression, symbolTable);

    if (stepExpression != nullptr)
    {
        step = integerArgument(stepExpression, symbolTable);
    }

    return EvaluatedRange{start, stop, step};
}
