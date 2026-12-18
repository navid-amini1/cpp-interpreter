# C++ Interpreter

A tree-walking interpreter for a small, indentation-based language. Written in C++20, it supports recursive functions, loops, branching, strings and mutable lists.

## Run a program

Build with GNU Make and a C++20 compiler. From the project root, run

```sh
make
./interpreter.x examples/factorial.txt
```

The [factorial example](examples/factorial.txt) prints `120`. Each recursive call gets its own binding for `n`.

```python
def factorial(n):
    if n == 0:
        return 1
    return n * factorial(n - 1)

print factorial(5)
```

Two more programs demonstrate how the interpreter handles side effects.

| Command | What to look for | Output |
| --- | --- | --- |
| `./interpreter.x tests/phase5/increment-all.txt` | A function updates the caller’s list in place. | `7` |
| `./interpreter.x tests/phase5/ordered-input.txt < tests/phase5/ordered-input.in` | Function arguments read input from left to right. | `13` |

## How execution works

1. [Tokenizer.cpp](Tokenizer.cpp) reads the source and tracks indentation to identify block boundaries.
2. [Parser.cpp](Parser.cpp) builds expression and statement trees and registers function definitions before execution. This lets functions call one another recursively.
3. [Statements.cpp](Statements.cpp) and [Expr.cpp](Expr.cpp) evaluate the trees. A return value travels through nested blocks and loops back to the caller.
4. [Functions.cpp](Functions.cpp) creates a fresh local symbol table for each call. Primitive arguments are copied. List arguments share storage, so changing an element affects the caller, while assigning a new list to the parameter only changes its local binding.

When writing a program, put function definitions before executable statements and end the file with a newline. Every function call must reach a `return` with a value, even if the caller discards it.

## Testing

The [test suite](tests/README.md) uses Python 3.9 or later to run 308 programs and check exit codes, output and error messages. A separate C++ test checks list reference counts across function calls and error paths.

```sh
make test
make sanitize
make clean
```

The sanitizer build enables AddressSanitizer, UndefinedBehaviorSanitizer and leak detection. If the host blocks LeakSanitizer, run `make sanitize ASAN_OPTIONS=detect_leaks=0` to run the remaining checks.

## Credits

Built on the Phase 4 interpreter by Guillermo and Navidurrehman Amini.
