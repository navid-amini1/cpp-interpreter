#include <cstdlib>
#include <exception>
#include <fstream>
#include <iostream>

#include "Parser.hpp"
#include "SymbolTable.hpp"
#include "Tokenizer.hpp"

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        std::cerr << "usage: " << argv[0] << " nameOfAnInputFile\n";
        return EXIT_FAILURE;
    }

    std::ifstream inputStream{argv[1]};
    if (!inputStream.is_open())
    {
        std::cerr << "Unable to open " << argv[1] << ".\n";
        return EXIT_FAILURE;
    }

    try
    {
        Tokenizer tokenizer{inputStream};
        Parser parser{tokenizer};
        Program program;
        parser.program(program);
        SymbolTable globals{program.functions};
        delete program.body->evaluate(globals);
    }
    catch (const SourceError &)
    {
        return EXIT_FAILURE;
    }
    catch (const std::exception &error)
    {
        std::cerr << "Runtime error: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
