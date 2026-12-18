#include <sstream>
#include <string>
#include <utility>

#include "ValueDescriptor.hpp"

IntegerValueDescriptor::IntegerValueDescriptor(std::int64_t value) : integerValue{value} {}

ValueDescriptor::Type IntegerValueDescriptor::type() const
{
    return Type::integer;
}

std::string IntegerValueDescriptor::typeName() const
{
    return "integer";
}

std::string IntegerValueDescriptor::toString() const
{
    return std::to_string(integerValue);
}

ValueDescriptor *IntegerValueDescriptor::clone() const
{
    return new IntegerValueDescriptor(integerValue);
}

std::int64_t IntegerValueDescriptor::value() const
{
    return integerValue;
}

DoubleValueDescriptor::DoubleValueDescriptor(double value) : doubleValue{value} {}

ValueDescriptor::Type DoubleValueDescriptor::type() const
{
    return Type::doubleValue;
}

std::string DoubleValueDescriptor::typeName() const
{
    return "double";
}

std::string DoubleValueDescriptor::toString() const
{
    std::ostringstream text; // default stream formatting, the same as std::cout << doubleValue
    text << doubleValue;
    return text.str();
}

ValueDescriptor *DoubleValueDescriptor::clone() const
{
    return new DoubleValueDescriptor(doubleValue);
}

double DoubleValueDescriptor::value() const
{
    return doubleValue;
}

BooleanValueDescriptor::BooleanValueDescriptor(bool value) : booleanValue{value} {}

ValueDescriptor::Type BooleanValueDescriptor::type() const
{
    return Type::boolean;
}

std::string BooleanValueDescriptor::typeName() const
{
    return "boolean";
}

std::string BooleanValueDescriptor::toString() const
{
    if (booleanValue)
    {
        return "True";
    }
    return "False";
}

ValueDescriptor *BooleanValueDescriptor::clone() const
{
    return new BooleanValueDescriptor(booleanValue);
}

bool BooleanValueDescriptor::value() const
{
    return booleanValue;
}

StringValueDescriptor::StringValueDescriptor(std::string value) : stringValue{std::move(value)} {}

ValueDescriptor::Type StringValueDescriptor::type() const
{
    return Type::string;
}

std::string StringValueDescriptor::typeName() const
{
    return "string";
}

std::string StringValueDescriptor::toString() const
{
    return stringValue;
}

ValueDescriptor *StringValueDescriptor::clone() const
{
    return new StringValueDescriptor(stringValue);
}

const std::string &StringValueDescriptor::value() const
{
    return stringValue;
}

static ListElementType elementTypeOf(const ValueDescriptor &value)
{
    if (value.type() == ValueDescriptor::Type::integer || value.type() == ValueDescriptor::Type::doubleValue)
    {
        return ListElementType::numeric;
    }
    if (value.type() == ValueDescriptor::Type::boolean)
    {
        return ListElementType::boolean;
    }
    return ListElementType::string;
}

static std::string categoryName(ListElementType category)
{
    if (category == ListElementType::numeric)
    {
        return "numeric";
    }
    if (category == ListElementType::boolean)
    {
        return "boolean";
    }
    if (category == ListElementType::string)
    {
        return "string";
    }
    return "unset";
}

ListObject::ListObject(ListElementType initialType) : category{initialType} {}

ListObject::~ListObject()
{
    for (ValueDescriptor *element : elements)
    {
        delete element;
    }
}

void ListObject::retain()
{
    ++references;
}

bool ListObject::release()
{
    --references;
    return references == 0;
}

std::size_t ListObject::referenceCount() const
{
    return references;
}

std::size_t ListObject::size() const
{
    return elements.size();
}

ListElementType ListObject::elementType() const
{
    return category;
}

const ValueDescriptor *ListObject::elementAt(std::size_t index) const
{
    return elements[index];
}

ValueDescriptor *ListObject::cloneElementAt(std::size_t index) const
{
    return elements[index]->clone();
}

std::string ListObject::elementProblem(const ValueDescriptor &value) const
{
    if (value.type() == ValueDescriptor::Type::list)
    {
        return "a list cannot contain another list";
    }
    if (category != ListElementType::unset && category != elementTypeOf(value))
    {
        return "a " + categoryName(category) + " list cannot hold " + value.typeName() + " values";
    }
    return "";
}

void ListObject::setElement(std::size_t index, ValueDescriptor *value)
{
    delete elements[index];
    elements[index] = value;
}

void ListObject::append(ValueDescriptor *value)
{
    if (category == ListElementType::unset)
    {
        category = elementTypeOf(*value);
    }
    elements.push_back(value);
}

ValueDescriptor *ListObject::pop()
{
    ValueDescriptor *last = elements.back();
    elements.pop_back();
    return last;
}

ListValueDescriptor::ListValueDescriptor(ListObject *object) : listObject{object}
{
    listObject->retain();
}

ListValueDescriptor::~ListValueDescriptor()
{
    if (listObject->release())
    {
        delete listObject;
    }
}

ValueDescriptor::Type ListValueDescriptor::type() const
{
    return Type::list;
}

std::string ListValueDescriptor::typeName() const
{
    return "list";
}

std::string ListValueDescriptor::toString() const
{
    std::string text = "[";
    for (std::size_t i = 0; i < listObject->size(); ++i)
    {
        if (i > 0)

        {
            text += ", ";
        }

        const ValueDescriptor *element = listObject->elementAt(i);

        if (element->type() == Type::string)

        {
            text += "\"" + element->toString() + "\"";
        }

        else
        {
            text += element->toString();
        }
    }

    return text + "]";
}

ValueDescriptor *ListValueDescriptor::clone() const
{
    return new ListValueDescriptor(listObject);
}

ListObject *ListValueDescriptor::object()
{
    return listObject;
}

const ListObject *ListValueDescriptor::object() const
{
    return listObject;
}