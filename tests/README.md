# Interpreter tests

Run `make test` from the project root. The runner checks exit status, standard output when an .out file exists, and diagnostic fragments when an .err file exists. An .in file provides standard input. An empty .out file requires no output, including on failure.

- valid and invalid contain regression programs from the earlier phases.
- phase4 covers input, conversions, conditions, strings, lists and aliasing.
- phase5 covers function definitions and calls, argument order, isolated scopes, nested returns, list mutation, direct and mutual recursion, and errors. Files beginning with syntax- or runtime- must fail.
- phase5/reference_counts.cpp checks a shared list before binding, inside the function, after a missing return, while a returned descriptor is live, and after the caller deletes or discards it.

Phase 5 requires a physical newline after the final nonblank line. The two formerly valid unterminated examples now have newline-terminated versions in valid. The runner removes the final newline from temporary copies of the two corresponding Phase 5 rejection cases and the legacy missing-loop-newline case. The empty-program fixture intentionally contains zero bytes.
