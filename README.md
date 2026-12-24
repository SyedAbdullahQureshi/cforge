# CForge — A C Compiler Written in C

A serious, incrementally-developed C compiler implementation written in C from scratch. This project serves as both a portfolio piece demonstrating systems programming principles and a platform for exploring compiler architecture and optimization techniques.

## Project Status

**Phase 0: Repository Foundation** ✓

Current capabilities:
- Source file loading and management
- CLI argument parsing (`--help`, `--version`)
- Basic diagnostic framework
- Comprehensive test suite

Upcoming phases will incrementally add:
- Lexical analysis (tokenization)
- Parsing (AST construction)
- Semantic analysis
- Intermediate representation (IR)
- x86-64 code generation

## Building

### Prerequisites

- C99-compliant compiler (gcc, clang)
- Make
- macOS, Linux, or BSD

### Quick Start

```bash
# Build the compiler
make

# Run tests
make test

# Get help
./build/cforge --help

# Check version
./build/cforge --version

# Compile a C file
./build/cforge examples/hello.c
```

## Architecture

CForge follows a traditional multi-phase compiler architecture:

```
Source Code
    ↓
Lexer (Tokenizer)
    ↓
Parser (Syntax Analysis)
    ↓
AST (Abstract Syntax Tree)
    ↓
Semantic Analyzer
    ↓
Intermediate Representation (IR)
    ↓
Code Generator
    ↓
Assembly Output
    ↓
System Assembler/Linker
    ↓
Executable
```

Each phase is implemented incrementally and thoroughly tested before moving to the next.

### Code Organization

```
CForge/
├── include/          # Public header files
├── src/              # Compiler implementation
├── tests/            # Unit and integration tests
├── examples/         # Example C programs
├── docs/             # Architecture documentation
├── build/            # Build output (generated)
├── Makefile          # Build configuration
├── README.md         # This file
└── LICENSE           # MIT License
```

## Features (Planned)

### Phase 1: Source Manager
- Source file abstraction with line/column tracking
- Source location binding for error reporting
- Source snippet extraction for diagnostics

### Phase 2: Token System
- Token enumeration and structure
- Token location information
- Token debugging utilities

### Phase 3-4: Lexer
- Complete tokenization of C syntax
- Comprehensive error reporting
- Support for identifiers, keywords, literals, operators, comments

### Phase 5-11: Parser & Semantic Analysis
- Recursive descent parser
- Full C expression and statement parsing
- Symbol table management
- Type checking and validation

### Phase 12-20: Code Generation
- IR generation from typed AST
- x86-64 backend targeting
- Stack frame management
- Function calls and returns

### Phase 21+: Polish & Optimization
- Compiler debugging flags (`--tokens`, `--ast`, `--ir`, etc.)
- Safe optimizations (constant folding, dead code elimination)
- Comprehensive documentation
- End-to-end integration testing

## Testing

All development includes test coverage. Run tests with:

```bash
make test          # Clean, build, and run all tests
make run-tests     # Run tests without rebuilding
```

Each phase includes:
- Unit tests for individual components
- Integration tests for phase boundaries
- Regression tests to ensure prior work remains solid

## Development Philosophy

This project is built with several principles:

1. **One Phase at a Time**: Each phase is completed, tested, and committed before the next begins
2. **Real Engineering**: No fake commits, no artificial history—every commit represents genuine work
3. **Working Code**: No broken code is committed; all phases must build and test successfully
4. **Clear Architecture**: Each component has a well-defined responsibility and interface
5. **Testability**: Tests drive implementation; refactoring is guided by passing tests
6. **Memory Safety**: Proper allocation, deallocation, and error handling throughout
7. **Compiler Warnings**: Built with `-Wall -Wextra -Wpedantic`; all warnings are addressed

## Contributing

This is a solo portfolio project; contributions are not currently accepted. However, it may serve as a reference or inspiration for your own compiler projects.

## License

MIT License. See LICENSE file for details.

---

**Author**: Ali Hassan  
**Started**: August 2026  
**Repository**: [GitHub](https://github.com/alihassan/)

## Building this fork

The original compiler is by Ali Hassan. This fork uses the system C compiler
and tracks header dependencies for incremental builds. Choose a compiler with
`make CC=gcc` or `make CC=clang`. Use a separate build directory for each.

```sh
make BUILD_DIR=build/gcc CC=gcc all run-tests
```
