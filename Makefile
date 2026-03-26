# Makefile for quick compilation without CMake
# Usage: make or make all

CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
LDFLAGS = -lm

# Targets
.PHONY: all clean test help

all: diagnostics_program comprehensive_tests
	@echo ""
	@echo "════════════════════════════════════════"
	@echo "  Compilation completed successfully!"
	@echo "════════════════════════════════════════"
	@echo ""
	@echo "Available programs:"
	@echo "  ./diagnostics_program      - Main program"
	@echo "  ./comprehensive_tests      - Comprehensive tests"
	@echo ""
	@echo "To run: ./diagnostics_program"
	@echo "For tests: ./comprehensive_tests"
	@echo ""

# Main program
diagnostics_program: main.cpp diagnostics.cpp diagnostics.h
	@echo "Compiling main program..."
	$(CXX) $(CXXFLAGS) -o diagnostics_program main.cpp diagnostics.cpp $(LDFLAGS)
	@echo "✓ diagnostics_program created"

# Comprehensive tests
comprehensive_tests: comprehensive_tests.cpp diagnostics.cpp diagnostics.h
	@echo "Compiling tests..."
	$(CXX) $(CXXFLAGS) -o comprehensive_tests comprehensive_tests.cpp diagnostics.cpp $(LDFLAGS)
	@echo "✓ comprehensive_tests created"

# Run tests
test: comprehensive_tests
	@echo ""
	@echo "════════════════════════════════════════"
	@echo "  Running tests..."
	@echo "════════════════════════════════════════"
	@./comprehensive_tests

# Clean
clean:
	@echo "Cleaning compiled files..."
	rm -f diagnostics_program comprehensive_tests
	rm -rf results/
	@echo "✓ Cleaning completed"

# Clean + remove results
distclean: clean
	@echo "Full cleaning..."
	rm -rf build/
	find . -name "*.o" -delete
	@echo "✓ Full cleaning completed"

# Help
help:
	@echo ""
	@echo "════════════════════════════════════════"
	@echo "  Makefile for Diagnostics Project"
	@echo "════════════════════════════════════════"
	@echo ""
	@echo "Available commands:"
	@echo ""
	@echo "  make                  - Build all programs"
	@echo "  make all              - Same as above"
	@echo "  make diagnostics_program  - Build only main program"
	@echo "  make comprehensive_tests  - Build only tests"
	@echo "  make test             - Run tests"
	@echo "  make clean            - Remove compiled files"
	@echo "  make distclean        - Full cleaning"
	@echo "  make help             - Show this help"
	@echo ""
	@echo "Examples:"
	@echo "  make && ./diagnostics_program"
	@echo "  make test"
	@echo ""