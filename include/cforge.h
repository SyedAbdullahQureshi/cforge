#ifndef CFORGE_H
#define CFORGE_H

#include <stddef.h>

/* CForge compiler version */
#define CFORGE_VERSION_MAJOR 0
#define CFORGE_VERSION_MINOR 1
#define CFORGE_VERSION_PATCH 0

/* Source file abstraction (Phase 1) */
typedef struct source_file {
    const char *filename;
    char *contents;
    size_t length;
    int *line_offsets;      /* byte offset of each line */
    size_t num_lines;
} source_file_t;

/* Initialize and destroy source files */
source_file_t *source_file_create(const char *filename);
void source_file_destroy(source_file_t *file);

/* Utility functions */
int source_file_load(source_file_t *file);
int source_file_get_line_column(const source_file_t *file, size_t byte_offset, 
                                 size_t *out_line, size_t *out_column);

/* Extract a snippet from the source file (for error reporting) */
char *source_file_get_snippet(const source_file_t *file, size_t line_num, 
                               size_t *out_length);

#endif /* CFORGE_H */
