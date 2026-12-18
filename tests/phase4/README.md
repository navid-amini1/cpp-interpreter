# Phase 4 Tests

Run every test from the main project directory with the runner, or run one by hand:

```bash
make
./interpreter.x tests/phase4/list-shared-mutation.txt
./interpreter.x tests/phase4/input-redirected-average.txt < tests/phase4/input-redirected-average.in
```

## How the files are named

- `NAME.txt` is a program. `NAME.in` is the standard input for the program with the same name.
- Names that start with `runtime-` parse correctly and stop with a runtime error.
- Names that start with `syntax-` stop with a syntax error before anything runs.
- Every other program must finish successfully.

## Which test covers each item in the spec

### Conditional tests

| The spec asks for | Covered by |
|---|---|
| A true and false `if` | `if-true-and-false` |
| `if` with `else` | `if-with-else` |
| Multiple `elif` clauses | `if-multiple-elif` |
| A true `elif` that prevents later conditions from being evaluated | `if-true-elif-stops-later-conditions` |
| Nested conditionals | `if-nested` |
| Conditions inside loops and loops inside conditions | `if-inside-loops-and-loops-inside-if` |
| A non-Boolean condition | `runtime-if-condition-integer`, `runtime-elif-condition-string`, `runtime-if-condition-list` |

### `while` tests

| The spec asks for | Covered by |
|---|---|
| Zero, one, and several iterations | `while-zero-one-several` |
| A condition whose variables change in the suite | `while-condition-changes-in-suite` |
| Nested `while` and `for` loops | `while-nested-with-for` |
| A non-Boolean condition | `runtime-while-condition-string`, `runtime-while-condition-becomes-integer` |

### Input, conversion, and string tests

| The spec asks for | Covered by |
|---|---|
| Empty and nonempty input lines | `input-empty-and-nonempty-lines` |
| Leading and trailing spaces | `input-leading-and-trailing-spaces` |
| Successful and unsuccessful `int` conversions | `int-conversions-valid`, `int-of-integer`, `runtime-int-decimal-point`, `runtime-int-empty-string`, `runtime-int-surrounding-spaces`, `runtime-int-of-double`, `runtime-int-exponent`, `runtime-int-out-of-range`, `runtime-int-of-list` |
| Successful and unsuccessful `float` conversions | `float-conversions-valid`, `runtime-float-leading-point`, `runtime-float-trailing-point`, `runtime-float-exponent`, `runtime-float-of-boolean`, `runtime-float-word` |
| `len` on strings | `len-of-strings` |
| `split` with empty, whitespace-only, and multi-field strings | `split-fields`, `split-tab-separated-input` |
| Preservation of the string category for an empty `split` result | `runtime-split-empty-keeps-string-category`, `runtime-split-whitespace-keeps-string-category` |
| String indexing and index errors | `string-indexing`, `runtime-string-index-out-of-range`, `runtime-string-index-negative`, `runtime-string-index-double`, `runtime-string-index-string`, `runtime-string-assignment` |
| Reading redirected data from a test input file | `input-redirected-average`, `input-redirected-no-values`, `input-is-always-a-string` |

### List tests

| The spec asks for | Covered by |
|---|---|
| Empty untyped lists and empty lists with established numeric, Boolean, and string categories | `list-empty-categories` |
| A numeric list containing both integers and doubles | `list-numeric-integers-and-doubles` |
| Rejection of incompatible element types | `runtime-list-literal-boolean-and-integer`, `runtime-list-literal-number-and-string`, `runtime-list-inside-list`, `runtime-list-assign-wrong-category`, `runtime-list-category-from-first-append` |
| Reading and replacing elements | `list-read-and-replace` |
| Invalid index types and bounds | `runtime-list-index-double`, `runtime-list-index-boolean`, `runtime-list-index-out-of-range`, `runtime-list-index-negative`, `runtime-list-assign-index-out-of-range`, `runtime-list-assign-index-before-right-side` |
| Establishing the category of an empty list | `list-category-from-first-append` |
| Retaining the category after the final element is popped | `list-category-kept-after-pop`, `runtime-list-category-kept-after-pop` |
| Appending and popping | `list-append-and-pop` |
| Popping an empty list | `runtime-pop-empty-list` |
| List equality and inequality | `list-equality` |
| Shared mutation through two variable names | `list-shared-mutation` |
| Reassignment of one alias without changing the other | `list-reassign-one-alias` |
| Several aliases followed by reassignment and destruction | `list-several-aliases`, `list-self-assignment`, `list-append-one-alias-pop-other`, `list-element-copy-after-change` |

### Required runtime errors

| The spec asks for | Covered by |
|---|---|
| A non-Boolean `if`, `elif`, or `while` condition | `runtime-if-condition-integer`, `runtime-elif-condition-string`, `runtime-while-condition-string` |
| End of input reached by `input()` | `runtime-input-end-of-input` |
| An invalid `int` or `float` conversion | `runtime-int-decimal-point`, `runtime-float-exponent` |
| `len` applied to an unsupported datatype | `runtime-len-of-integer` |
| `split` applied to a non-string | `runtime-split-non-string` |
| A non-integer string or list index | `runtime-string-index-double`, `runtime-list-index-double` |
| A negative or out-of-range index | `runtime-string-index-negative`, `runtime-list-index-out-of-range` |
| Assignment to a string character | `runtime-string-assignment` |
| A list literal containing incompatible element categories | `runtime-list-literal-boolean-and-integer` |
| A list used as an element of another list | `runtime-list-inside-list` |
| Appending or assigning an incompatible value | `runtime-list-category-from-first-append`, `runtime-list-assign-wrong-category` |
| Appending to or popping from a non-list | `runtime-append-non-list`, `runtime-pop-non-list` |
| Popping an empty list | `runtime-pop-empty-list` |
| Ordering, arithmetic, or concatenation applied to lists | `runtime-list-ordering`, `runtime-list-arithmetic`, `runtime-list-concatenation` |

## Every test and what it prints

Printed lines are separated by ` \| `. For an error test, the last column is the phrase its error message contains.

| Test | What it checks | Prints | Error mentions |
|---|---|---|---|
| `if-true-and-false` | A true and false if | `x is big \| done` |  |
| `if-with-else` | if with else | `small \| two` |  |
| `if-multiple-elif` | Multiple elif clauses | `not passing \| D \| C \| B \| A` |  |
| `if-true-elif-stops-later-conditions` | A true elif that prevents later conditions from being evaluated | `medium \| missing and 1 / 0 were never evaluated` |  |
| `if-no-true-condition-no-else` | Every condition false and no else | `after` |  |
| `if-nested` | Nested conditionals | `a small, b big \| nested in elif` |  |
| `if-inside-loops-and-loops-inside-if` | Conditions inside loops and loops inside conditions | `0 even \| 1 odd \| 2 even \| 3 odd \| 4 even \| 5 odd \| 6` |  |
| `runtime-if-condition-integer` | A non-Boolean condition (if) | `before` | `if condition must be a boolean` |
| `runtime-elif-condition-string` | A non-Boolean condition (elif) | nothing | `elif condition must be a boolean` |
| `runtime-if-condition-list` | A list used as a condition | nothing | `if condition must be a boolean` |
| `syntax-elif-without-if` | elif with no if before it | nothing | `Parser::` |
| `syntax-else-without-if` | else with no if before it | nothing | `Parser::` |
| `syntax-else-at-wrong-level` | else at a different indentation level than its if | nothing | `Parser::` |
| `syntax-if-missing-colon` | if without a colon | nothing | `Parser::ifStatement` |
| `while-zero-one-several` | Zero, one, and several iterations | `once \| 0 \| 1 \| 2 \| 3` |  |
| `while-condition-changes-in-suite` | A condition whose variables change in the suite | `111 \| 45` |  |
| `while-nested-with-for` | Nested while and for loops | `* \| ** \| *** \| 00 \| 01 \| 10 \| 11` |  |
| `runtime-while-condition-string` | A non-Boolean condition (while) | nothing | `while condition must be a boolean` |
| `runtime-while-condition-becomes-integer` | A while condition checked on every pass | `1 \| 2` | `while condition must be a boolean` |
| `input-empty-and-nonempty-lines` | Empty and nonempty input lines | `[hello] \| [] \| [world] \| 0` |  |
| `input-leading-and-trailing-spaces` | Leading and trailing spaces are kept | `[   two  words   ] \| 16 \| ["two", "words"]` |  |
| `input-is-always-a-string` | input() returns a string even for 42 | `True \| False \| 43` |  |
| `input-redirected-average` | Reading redirected data from a test input file (the spec's example) | `16.9375` |  |
| `input-redirected-no-values` | The spec's example with a count of 0 | `no values` |  |
| `runtime-input-end-of-input` | End of input reached by input() | `only line` | `input() reached the end of input` |
| `syntax-input-with-argument` | input() with an argument is a syntax error | nothing | `input() takes no arguments` |
| `int-conversions-valid` | Successful int conversions | `42 \| -17 \| 8 \| 7 \| 0 \| 9223372036854775807 \| -9223372036854775808 \| 5 \| 10` |  |
| `int-of-integer` | int() of an integer gives the same integer | `24 \| 3` |  |
| `runtime-int-decimal-point` | Unsuccessful int: a decimal point | nothing | `int() cannot convert '4.5'` |
| `runtime-int-empty-string` | Unsuccessful int: an empty string | nothing | `int() cannot convert ''` |
| `runtime-int-surrounding-spaces` | Unsuccessful int: surrounding whitespace | nothing | `int() cannot convert ' 12'` |
| `runtime-int-of-double` | Unsuccessful int: a double | nothing | `int() cannot convert a double` |
| `runtime-int-exponent` | Unsuccessful int: exponent notation | nothing | `int() cannot convert '1e3'` |
| `runtime-int-out-of-range` | Unsuccessful int: does not fit in std::int64_t | nothing | `outside the range of std::int64_t` |
| `runtime-int-of-list` | Unsuccessful int: a list | nothing | `int() cannot convert a list` |
| `float-conversions-valid` | Successful float conversions | `42 \| 42.5 \| -0.25 \| 3 \| 7 \| 2.5 \| 7.5 \| 0.333333` |  |
| `runtime-float-leading-point` | Unsuccessful float: .5 | nothing | `float() cannot convert '.5'` |
| `runtime-float-trailing-point` | Unsuccessful float: 5. | nothing | `float() cannot convert '5.'` |
| `runtime-float-exponent` | Unsuccessful float: 1e3 | nothing | `float() cannot convert '1e3'` |
| `runtime-float-of-boolean` | Unsuccessful float: a Boolean | nothing | `float() cannot convert a boolean` |
| `runtime-float-word` | Unsuccessful float: not a number | nothing | `float() cannot convert 'abc'` |
| `len-of-strings` | len on strings | `5 \| 0 \| 5 \| 12 \| 5` |  |
| `split-fields` | split with empty, whitespace-only, and multi-field strings | `Ada \| Lovelace \| 36 \| 3 \| [] \| [] \| ["one"] \| ["a", "b", "c"] \| 0` |  |
| `split-tab-separated-input` | split at tabs as well as spaces | `["red", "green", "blue", "done"] \| 4` |  |
| `runtime-split-empty-keeps-string-category` | An empty split result keeps the string category | `[] \| ["fine"]` | `append(): a string list cannot hold integer values` |
| `runtime-split-whitespace-keeps-string-category` | A whitespace-only split result is a string list too | nothing | `a string list cannot hold boolean values` |
| `runtime-split-non-string` | split applied to a non-string | nothing | `split() needs a string, not integer` |
| `string-indexing` | String indexing | `p \| r \| r \| ss \| c \| 1 \| resrap` |  |
| `runtime-string-index-out-of-range` | A string index past the end | nothing | `index 6 is out of range for length 6` |
| `runtime-string-index-negative` | A negative string index | nothing | `index -1 is out of range` |
| `runtime-string-index-double` | A non-integer string index | nothing | `index must be an integer, not double` |
| `runtime-string-index-string` | A string used as an index | nothing | `index must be an integer, not string` |
| `runtime-string-assignment` | Assignment to a string character | nothing | `cannot assign to a character of a string` |
| `runtime-len-of-integer` | len applied to an unsupported datatype | nothing | `len() needs a string or a list, not integer` |
| `runtime-subscript-integer` | Subscripting something that isn't a string or list | nothing | `subscript needs a string or a list, not integer` |
| `list-empty-categories` | Empty untyped lists and empty lists with established numeric, Boolean, and string categories | `[] \| [] \| [] \| [] \| True \| True \| ["anything works first"] \| [2.5] \| [False] \| ["y"]` |  |
| `list-numeric-integers-and-doubles` | A numeric list containing both integers and doubles | `[1, 2.5, 3] \| 4 \| 0.5 \| 5 \| 1 \| [1, 2.5, 3, 4, 0.125] \| 5` |  |
| `list-literal-printing` | Printing every kind of list | `[1, 2.5, 3] \| [True, False] \| ["red", "blue"] \| [] \| [1, 25, 0.1] \| ["", "two words"] \| [-3, 3, 6]` |  |
| `runtime-list-literal-boolean-and-integer` | Rejection of incompatible element types in a literal | nothing | `list literal: a boolean list cannot hold integer values` |
| `runtime-list-literal-number-and-string` | A list literal mixing numbers and strings | nothing | `a numeric list cannot hold string values` |
| `runtime-list-inside-list` | A list used as an element of another list | nothing | `a list cannot contain another list` |
| `list-read-and-replace` | Reading and replacing elements | `20 \| [10, 25, 30] \| 40 \| [40, 25, 0.5] \| ["a", "z"] \| [True]` |  |
| `runtime-list-index-double` | An invalid list index type | nothing | `index must be an integer, not double` |
| `runtime-list-index-boolean` | A Boolean used as a list index | nothing | `index must be an integer, not boolean` |
| `runtime-list-index-out-of-range` | A list index past the end | nothing | `index 3 is out of range for length 3` |
| `runtime-list-index-negative` | A negative list index | nothing | `index -1 is out of range` |
| `runtime-list-assign-index-out-of-range` | Element assignment with an out-of-range index | nothing | `index 2 is out of range for length 2` |
| `runtime-list-assign-index-before-right-side` | An invalid index stops before the right side is evaluated | nothing | `index 5 is out of range` |
| `runtime-list-assign-wrong-category` | Assigning an incompatible value | nothing | `element assignment: a numeric list cannot hold string values` |
| `runtime-list-assign-to-non-list` | Element assignment to a variable that isn't a list | nothing | `element assignment needs a list, not integer` |
| `list-category-from-first-append` | Establishing the category of an empty list | `[3, 1.5] \| ["Ada"]` |  |
| `runtime-list-category-from-first-append` | Once set, an empty list's category is enforced | nothing | `append(): a numeric list cannot hold string values` |
| `list-category-kept-after-pop` | Retaining the category after the final element is popped | `[] \| 0 \| [9.5]` |  |
| `runtime-list-category-kept-after-pop` | An emptied list still rejects other categories | nothing | `a numeric list cannot hold string values` |
| `list-append-and-pop` | Appending and popping | `[0, 10, 20, 30] \| 30 \| 20 \| [0, 10] \| [0, 10, 99] \| 100 \| 2` |  |
| `runtime-pop-empty-list` | Popping an empty list | `1` | `pop() from an empty list` |
| `runtime-pop-non-list` | Popping from a non-list | nothing | `pop() needs a list, not string` |
| `runtime-append-non-list` | Appending to a non-list | nothing | `append() needs a list, not integer` |
| `runtime-append-checks-list-first` | append checks its first argument before evaluating the second | nothing | `append() needs a list, not integer` |
| `syntax-append-as-expression` | append cannot be used as an expression | nothing | `Parser::` |
| `list-equality` | List equality and inequality | `True \| True \| True \| False \| False \| True \| False \| True \| True \| True \| False \| True` |  |
| `list-shared-mutation` | Shared mutation through two variable names | `99 \| [99, 2, 3] \| 3 \| [99, 2] \| True` |  |
| `list-reassign-one-alias` | Reassignment of one alias without changing the other | `1 \| 7 \| [1, 2] \| [70, 8]` |  |
| `list-several-aliases` | Several aliases followed by reassignment and destruction (the ownership guide's sequence) | `99 \| 99 \| 99 \| False \| finished \| 0` |  |
| `list-self-assignment` | Self-assignment and repeated assignment between aliases | `[5, 6] \| [5, 6, 7] \| True` |  |
| `list-append-one-alias-pop-other` | Append through one alias and pop through another | `y \| ["x"] \| 1` |  |
| `list-element-copy-after-change` | An element read before the list changes keeps its old value | `1 \| 100 \| 2 \| [100, 5]` |  |
| `list-passed-through-expressions` | Temporary lists from literals and split | `5 \| 3 \| c \| 9 \| 2` |  |
| `list-str-and-print-agree` | str of a list matches print | `[1, 2.5, 3] \| list: ["red", "blue"] \| True \| [][]` |  |
| `list-len` | len on lists | `0 \| 3 \| 5 \| [0, 1, 4, 9, 16]` |  |
| `runtime-list-ordering` | Ordering applied to lists | nothing | `unsupported operand types for '<': list and list` |
| `runtime-list-concatenation` | Concatenation applied to lists | nothing | `unsupported operand types for '+': list and list` |
| `runtime-list-arithmetic` | Arithmetic applied to a list | nothing | `unsupported operand types for '*': list and integer` |
| `runtime-error-in-list-literal-cleans-up` | An error part way through a list literal | nothing | `use of undefined variable 'missing'` |
| `syntax-chained-subscript` | Chained subscripts are not part of this phase | nothing | `Parser::` |
| `syntax-missing-close-bracket` | A list literal missing its closing bracket | nothing | `Parser::` |
| `syntax-reserved-word-as-variable` | len, split, append, and pop are reserved | nothing | `Parser::` |
| `list-many-operations` | Many list operations for the memory checker | `44850 \| 200 \| 199` |  |

