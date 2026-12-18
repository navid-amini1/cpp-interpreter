#include "Functions.hpp"
#include <cassert>
#include <stdexcept>

// Inspect the real call environment without adding a built-in to the language.
class CheckReferences final : public Statement
{
public:
    explicit CheckReferences(const ListObject *expected) : expected{expected} {}
    void print() const override {}
    ValueDescriptor *evaluate(SymbolTable &locals) const override
    {
        const auto *a = static_cast<const ListValueDescriptor *>(locals.getValueFor("a"));
        const auto *b = static_cast<const ListValueDescriptor *>(locals.getValueFor("b"));
        assert(a != b);
        assert(a->object() == expected && b->object() == expected);
        assert(expected->referenceCount() == 3);
        return nullptr;
    }

private:
    const ListObject *expected;
};

static Token identifier(const std::string &name)
{
    Token token;
    token.setIdentifier(name);
    return token;
}

int main()
{
    Program program;
    SymbolTable globals{program.functions};
    auto *object = new ListObject();
    globals.setValueFor("items", new ListValueDescriptor(object));
    auto &definition = program.functions.definitions.try_emplace("share", "share").first->second;
    definition.parameters = {"a", "b"};
    definition.body = new Statements();
    definition.body->addStatement(new CheckReferences(object));

    auto *call = new FunctionCallExpr(identifier("share"));
    call->addArgument(new Variable(identifier("items")));
    call->addArgument(new Variable(identifier("items")));
    CallStatement discard(call);
    assert(object->referenceCount() == 1);

    // Falling off the end must also release both parameter descriptors.
    try
    {
        delete discard.evaluate(globals);
        assert(false);
    }
    catch (const std::runtime_error &error)
    {
        assert(std::string(error.what()).find("without returning") != std::string::npos);
    }
    assert(object->referenceCount() == 1);

    definition.body->addStatement(new ReturnStatement(new Variable(identifier("a"))));
    auto *result = call->evaluate(globals);
    assert(object->referenceCount() == 2);
    delete result;
    assert(object->referenceCount() == 1);
    delete discard.evaluate(globals);
    assert(object->referenceCount() == 1);
}
