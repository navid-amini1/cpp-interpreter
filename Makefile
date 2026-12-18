CXX = c++
CXXFLAGS = -g -std=c++20 -Wall -Wextra -Wpedantic
TARGET = interpreter.x
CORE = Functions.cpp Token.cpp Tokenizer.cpp Parser.cpp Expr.cpp SymbolTable.cpp Statements.cpp ValueDescriptor.cpp
OBJECTS = $(CORE:.cpp=.o)
HEADERS = $(wildcard *.hpp)
REF_TEST = tests/phase5/reference_counts.cpp
SAN_FLAGS = -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie
ASAN_OPTIONS ?= detect_leaks=1

$(TARGET): $(OBJECTS) main.o
	$(CXX) $(CXXFLAGS) -o $@ $^

%.o: %.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

reference-counts.x: $(OBJECTS) $(REF_TEST) $(HEADERS)
	$(CXX) $(CXXFLAGS) -I. $(OBJECTS) $(REF_TEST) -o $@

.PHONY: test sanitize clean

test: $(TARGET) reference-counts.x
	python3 tests/run_tests.py
	./reference-counts.x

interpreter-sanitize.x: $(CORE) main.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(CORE) main.cpp -o $@

reference-sanitize.x: $(CORE) $(REF_TEST) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) -I. $(CORE) $(REF_TEST) -o $@

sanitize: interpreter-sanitize.x reference-sanitize.x
	ASAN_OPTIONS=$(ASAN_OPTIONS) UBSAN_OPTIONS=halt_on_error=1 python3 tests/run_tests.py ./interpreter-sanitize.x
	ASAN_OPTIONS=$(ASAN_OPTIONS) UBSAN_OPTIONS=halt_on_error=1 ./reference-sanitize.x

clean:
	rm -f $(OBJECTS) main.o $(TARGET) reference-counts.x interpreter-sanitize.x reference-sanitize.x
