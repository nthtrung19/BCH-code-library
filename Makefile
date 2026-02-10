# Makefile for BCH (63,56) Encoder/Decoder

CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c99
LDFLAGS =

# Source files
SOURCES = bch.c
HEADERS = bch.h
OBJECTS = $(SOURCES:.c=.o)

# Targets
LIBRARY = libbch.a
EXAMPLE = bch_example
TEST = bch_test

.PHONY: all clean test example

all: $(LIBRARY) $(EXAMPLE) $(TEST)

# Build static library
$(LIBRARY): $(OBJECTS)
	ar rcs $@ $^
	@echo "Built library: $@"

# Build example program
$(EXAMPLE): bch_example.o $(LIBRARY)
	$(CC) $(CFLAGS) -o $@ $< -L. -lbch $(LDFLAGS)
	@echo "Built example: $@"

# Build test program
$(TEST): bch_test.o $(LIBRARY)
	$(CC) $(CFLAGS) -o $@ $< -L. -lbch $(LDFLAGS)
	@echo "Built test: $@"

# Compile object files
%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

# Run tests
test: $(TEST)
	@echo "Running tests..."
	./$(TEST)

# Run example
example: $(EXAMPLE)
	@echo "Running example..."
	./$(EXAMPLE)

# Clean build artifacts
clean:
	rm -f $(OBJECTS) bch_example.o bch_test.o
	rm -f $(LIBRARY) $(EXAMPLE) $(TEST)
	@echo "Cleaned build artifacts"

# Help
help:
	@echo "BCH (63,56) Encoder/Decoder Makefile"
	@echo ""
	@echo "Targets:"
	@echo "  all      - Build library, example, and test (default)"
	@echo "  test     - Build and run test program"
	@echo "  example  - Build and run example program"
	@echo "  clean    - Remove all build artifacts"
	@echo "  help     - Show this help message"
