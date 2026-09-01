# CForge Architecture

## Overview

CForge is a single-pass compiler for a subset of C, built incrementally with clear phase boundaries and comprehensive testing at each step.

## Phase 0: Repository Foundation

**Status**: ✓ Complete

**Components**:
- Source file abstraction (`source_file_t`)
- CLI skeleton with `--help` and `--version`
- Basic build infrastructure (Makefile)
- Test runner framework
- Documentation scaffolding

**Key Files**:
- `include/cforge.h` - Public API
- `src/main.c` - CLI entry point
- `src/source_file.c` - Source file loading and line tracking
- `tests/test_runner.c` - Test infrastructure

## Upcoming Phases

### Phase 1: Source Manager
Further develop source file abstraction:
- Source location tracking (byte offset → line/column)
- Source snippet extraction for error messages
- Multiple source file support

### Phase 2-4: Lexical Analysis
Tokenize source code:
- Recognize identifiers and keywords
- Parse integer and character literals
- Handle operators and delimiters
- Report lexical errors

### Phase 5-11: Parsing & Semantic Analysis
Build abstract syntax tree and validate:
- Expression parsing (with precedence/associativity)
- Statement parsing (if/while/for/blocks)
- Function definitions
- Symbol table and scope management
- Type checking

### Phase 12-20: Code Generation
Translate AST to machine code:
- Intermediate Representation (IR) generation
- x86-64 backend
- Function prologue/epilogue
- Stack frame management

### Phase 21+: Testing & Optimization
Integration and robustness:
- End-to-end testing
- Compiler debugging flags
- Safe optimizations

## Memory Management

CForge manages memory explicitly:

- All allocations use `malloc()` with null-checks
- All heap structures have corresponding `destroy()` functions
- No global state (except CLI-level constants)
- Clear ownership model for each data structure

Example pattern:
```c
source_file_t *file = source_file_create("example.c");
if (file == NULL) { /* handle error */ }
/* ... use file ... */
source_file_destroy(file);
```

## Testing Strategy

- Unit tests for each component
- Integration tests at phase boundaries
- Regression tests to ensure stability
- Test-driven development practices

Run with:
```bash
make test
```

## Compilation Pipeline

Current (Phase 0):
```
Source File
    ↓
Loaded in Memory
    ↓
Ready for Next Phase
```

Final (Phases 1-20):
```
Source File
    ↓
Lexer
    ↓
Parser
    ↓
Semantic Analyzer
    ↓
IR Generator
    ↓
Code Generator (x86-64)
    ↓
Assembly (.s)
    ↓
System Assembler
    ↓
Object File (.o)
    ↓
System Linker
    ↓
Executable
```

## Error Handling

Early phases use:
- Return codes (`0` for success, non-zero for failure)
- Error messages printed to `stderr`
- Source location information

Later phases will add:
- Structured diagnostic system
- Source code snippets in errors
- Multiple errors per compilation pass
