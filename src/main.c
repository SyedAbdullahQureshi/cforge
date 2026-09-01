#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/cforge.h"

/* CLI command constants */
#define ARG_HELP    "--help"
#define ARG_VERSION "--version"
#define ARG_TOKENS  "--tokens"
#define ARG_AST     "--ast"

/* Function declarations */
static void print_version(void);
static void print_help(const char *program_name);
static int handle_compile(int argc, char **argv);

/* Print version information */
static void print_version(void)
{
    printf("CForge %d.%d.%d\n", 
           CFORGE_VERSION_MAJOR, 
           CFORGE_VERSION_MINOR, 
           CFORGE_VERSION_PATCH);
    printf("A C compiler written in C\n");
}

/* Print help message */
static void print_help(const char *program_name)
{
    printf("Usage: %s [options] <file.c>\n\n", program_name);
    printf("Options:\n");
    printf("  --help              Show this help message\n");
    printf("  --version           Show version information\n");
    printf("  --tokens            Dump token stream\n");
    printf("  --ast               Dump abstract syntax tree\n");
    printf("\nExamples:\n");
    printf("  %s --version\n", program_name);
    printf("  %s hello.c\n", program_name);
    printf("  %s --tokens hello.c\n", program_name);
}

/* Stub for main compilation logic */
static int handle_compile(int argc, char **argv)
{
    /* Phase 0: Just verify that we can load a source file */
    if (argc < 2) {
        fprintf(stderr, "Error: no input file specified\n");
        return 1;
    }

    const char *filename = argv[argc - 1];
    source_file_t *file = source_file_create(filename);
    
    if (file == NULL) {
        fprintf(stderr, "Error: could not create source file structure\n");
        return 1;
    }

    if (source_file_load(file) != 0) {
        fprintf(stderr, "Error: could not load file '%s'\n", filename);
        source_file_destroy(file);
        return 1;
    }

    printf("Successfully loaded source file: %s (%zu bytes, %zu lines)\n",
           filename, file->length, file->num_lines);

    /* Check for debug flags */
    for (int i = 1; i < argc - 1; i++) {
        if (strcmp(argv[i], ARG_TOKENS) == 0) {
            printf("[tokens] flag recognized (not yet implemented)\n");
        } else if (strcmp(argv[i], ARG_AST) == 0) {
            printf("[ast] flag recognized (not yet implemented)\n");
        }
    }

    source_file_destroy(file);
    return 0;
}

/* Main entry point */
int main(int argc, char **argv)
{
    if (argc < 2) {
        print_help(argv[0]);
        return 1;
    }

    const char *arg = argv[1];

    if (strcmp(arg, ARG_HELP) == 0) {
        print_help(argv[0]);
        return 0;
    } else if (strcmp(arg, ARG_VERSION) == 0) {
        print_version();
        return 0;
    }

    /* Otherwise, try to compile */
    return handle_compile(argc, argv);
}
