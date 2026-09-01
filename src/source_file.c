#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/cforge.h"

/* Internal helper to count lines in buffer */
static size_t count_lines(const char *contents, size_t length)
{
    if (length == 0) {
        return 0;
    }
    
    size_t count = 1; /* At least one line */
    for (size_t i = 0; i < length; i++) {
        if (contents[i] == '\n') {
            /* Don't count trailing newline as creating a new line */
            if (i + 1 < length) {
                count++;
            }
        }
    }
    return count;
}

/* Create a source file structure */
source_file_t *source_file_create(const char *filename)
{
    if (filename == NULL) {
        return NULL;
    }

    source_file_t *file = (source_file_t *)malloc(sizeof(source_file_t));
    if (file == NULL) {
        return NULL;
    }

    file->filename = filename;
    file->contents = NULL;
    file->length = 0;
    file->line_offsets = NULL;
    file->num_lines = 0;

    return file;
}

/* Load file contents from disk */
int source_file_load(source_file_t *file)
{
    if (file == NULL || file->filename == NULL) {
        return -1;
    }

    FILE *fp = fopen(file->filename, "rb");
    if (fp == NULL) {
        return -1;
    }

    /* Get file size */
    fseek(fp, 0, SEEK_END);
    long file_size = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    if (file_size < 0) {
        fclose(fp);
        return -1;
    }

    /* Read file contents */
    file->contents = (char *)malloc(file_size + 1);
    if (file->contents == NULL) {
        fclose(fp);
        return -1;
    }

    size_t bytes_read = fread(file->contents, 1, file_size, fp);
    fclose(fp);

    if ((long)bytes_read != file_size) {
        free(file->contents);
        file->contents = NULL;
        return -1;
    }

    file->contents[file_size] = '\0';
    file->length = file_size;

    /* Count and record line offsets */
    file->num_lines = count_lines(file->contents, file->length);
    file->line_offsets = (int *)malloc(sizeof(int) * file->num_lines);
    if (file->line_offsets == NULL) {
        free(file->contents);
        file->contents = NULL;
        return -1;
    }

    file->line_offsets[0] = 0;
    size_t line_idx = 1;
    for (size_t i = 0; i < file->length && line_idx < file->num_lines; i++) {
        if (file->contents[i] == '\n') {
            file->line_offsets[line_idx] = i + 1;
            line_idx++;
        }
    }

    return 0;
}

/* Get line and column from byte offset */
int source_file_get_line_column(const source_file_t *file, size_t byte_offset,
                                 size_t *out_line, size_t *out_column)
{
    if (file == NULL || out_line == NULL || out_column == NULL) {
        return -1;
    }

    /* Binary search for line */
    size_t line = 0;
    for (size_t i = 0; i < file->num_lines; i++) {
        if ((size_t)file->line_offsets[i] <= byte_offset) {
            line = i;
        } else {
            break;
        }
    }

    *out_line = line + 1; /* 1-indexed */
    *out_column = byte_offset - file->line_offsets[line] + 1; /* 1-indexed */

    return 0;
}

/* Extract a line snippet from the source file (for error reporting) */
char *source_file_get_snippet(const source_file_t *file, size_t line_num,
                               size_t *out_length)
{
    if (file == NULL || out_length == NULL || line_num < 1 || line_num > file->num_lines) {
        if (out_length != NULL) {
            *out_length = 0;
        }
        return NULL;
    }

    /* Get start of line */
    size_t line_idx = line_num - 1;
    int line_start = file->line_offsets[line_idx];

    /* Find end of line (newline or end of file) */
    int line_end = line_start;
    while (line_end < (int)file->length && file->contents[line_end] != '\n') {
        line_end++;
    }

    size_t line_length = line_end - line_start;

    /* Allocate buffer for snippet */
    char *snippet = (char *)malloc(line_length + 1);
    if (snippet == NULL) {
        *out_length = 0;
        return NULL;
    }

    /* Copy line content */
    memcpy(snippet, &file->contents[line_start], line_length);
    snippet[line_length] = '\0';

    *out_length = line_length;
    return snippet;
}

/* Destroy a source file structure and free resources */
void source_file_destroy(source_file_t *file)
{
    if (file == NULL) {
        return;
    }

    if (file->contents != NULL) {
        free(file->contents);
        file->contents = NULL;
    }

    if (file->line_offsets != NULL) {
        free(file->line_offsets);
        file->line_offsets = NULL;
    }

    free(file);
}
