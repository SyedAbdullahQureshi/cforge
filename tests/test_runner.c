#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/cforge.h"

/* Test framework macros */
#define TEST_ASSERT(condition, message) \
    do { \
        if (!(condition)) { \
            fprintf(stderr, "  ✗ FAILED: %s\n", (message)); \
            return 0; \
        } \
    } while (0)

#define TEST_ASSERT_EQUAL(a, b, message) \
    TEST_ASSERT((a) == (b), (message))

#define TEST_ASSERT_NOT_NULL(ptr, message) \
    TEST_ASSERT((ptr) != NULL, (message))

#define TEST_ASSERT_NULL(ptr, message) \
    TEST_ASSERT((ptr) == NULL, (message))

/* Test counters */
static int tests_run = 0;
static int tests_passed = 0;
static int tests_failed = 0;

/* Test runner helper */
static void run_test(const char *test_name, int (*test_func)(void))
{
    tests_run++;
    printf("Test: %s\n", test_name);
    
    if (test_func()) {
        tests_passed++;
        printf("  ✓ PASSED\n");
    } else {
        tests_failed++;
    }
}

/* Test: source_file_create returns valid pointer */
static int test_source_file_create(void)
{
    source_file_t *file = source_file_create("test.c");
    TEST_ASSERT_NOT_NULL(file, "source_file_create returns non-NULL");
    TEST_ASSERT_EQUAL((long)file->length, 0, "initial length is 0");
    TEST_ASSERT_NULL(file->contents, "initial contents is NULL");
    source_file_destroy(file);
    return 1;
}

/* Test: source_file_destroy handles NULL */
static int test_source_file_destroy_null(void)
{
    source_file_destroy(NULL);  /* Should not crash */
    return 1;
}

/* Test: source_file_load on non-existent file fails gracefully */
static int test_source_file_load_nonexistent(void)
{
    source_file_t *file = source_file_create("/tmp/nonexistent_cforge_test_file_12345.c");
    TEST_ASSERT_NOT_NULL(file, "file structure created");
    
    int result = source_file_load(file);
    TEST_ASSERT_EQUAL(result, -1, "load returns -1 for non-existent file");
    TEST_ASSERT_NULL(file->contents, "contents remain NULL");
    
    source_file_destroy(file);
    return 1;
}

/* Test: source_file_load reads a simple file */
static int test_source_file_load_simple(void)
{
    const char *test_filename = "/tmp/cforge_test_simple.c";
    const char *test_content = "int main() {\n    return 0;\n}\n";
    
    /* Write test file */
    FILE *fp = fopen(test_filename, "w");
    if (fp == NULL) {
        fprintf(stderr, "  Could not create test file\n");
        return 0;
    }
    fprintf(fp, "%s", test_content);
    fclose(fp);
    
    /* Test loading */
    source_file_t *file = source_file_create(test_filename);
    TEST_ASSERT_NOT_NULL(file, "file structure created");
    
    int result = source_file_load(file);
    TEST_ASSERT_EQUAL(result, 0, "load succeeds");
    TEST_ASSERT_NOT_NULL(file->contents, "contents loaded");
    TEST_ASSERT_EQUAL((long)file->length, (long)strlen(test_content), "correct length");
    TEST_ASSERT_EQUAL(file->num_lines, 3, "correct line count");
    
    source_file_destroy(file);
    
    /* Clean up test file */
    remove(test_filename);
    return 1;
}

/* Test: line/column calculation */
static int test_source_file_get_line_column(void)
{
    const char *test_filename = "/tmp/cforge_test_lines.c";
    const char *test_content = "a\nbc\ndef";  /* 3 lines */
    
    /* Write test file */
    FILE *fp = fopen(test_filename, "w");
    if (fp == NULL) {
        fprintf(stderr, "  Could not create test file\n");
        return 0;
    }
    fprintf(fp, "%s", test_content);
    fclose(fp);
    
    /* Test line/column calculation */
    source_file_t *file = source_file_create(test_filename);
    if (source_file_load(file) != 0) {
        fprintf(stderr, "  Could not load test file\n");
        return 0;
    }
    
    size_t line, column;
    
    /* First character */
    source_file_get_line_column(file, 0, &line, &column);
    TEST_ASSERT_EQUAL(line, 1, "line 1");
    TEST_ASSERT_EQUAL(column, 1, "column 1");
    
    /* After newline */
    source_file_get_line_column(file, 2, &line, &column);
    TEST_ASSERT_EQUAL(line, 2, "line 2");
    TEST_ASSERT_EQUAL(column, 1, "column 1");
    
    source_file_destroy(file);
    remove(test_filename);
    return 1;
}

/* Test: source snippet extraction */
static int test_source_file_get_snippet(void)
{
    const char *test_filename = "/tmp/cforge_test_snippet.c";
    const char *test_content = "int main() {\n    return 0;\n}\n";
    
    /* Write test file */
    FILE *fp = fopen(test_filename, "w");
    if (fp == NULL) {
        fprintf(stderr, "  Could not create test file\n");
        return 0;
    }
    fprintf(fp, "%s", test_content);
    fclose(fp);
    
    /* Test snippet extraction */
    source_file_t *file = source_file_create(test_filename);
    if (source_file_load(file) != 0) {
        fprintf(stderr, "  Could not load test file\n");
        return 0;
    }
    
    /* Get first line */
    size_t length;
    char *snippet = source_file_get_snippet(file, 1, &length);
    TEST_ASSERT_NOT_NULL(snippet, "snippet not NULL");
    TEST_ASSERT_EQUAL((long)length, 12, "snippet length correct");
    TEST_ASSERT(strcmp(snippet, "int main() {") == 0, "snippet content correct");
    free(snippet);
    
    /* Get second line */
    snippet = source_file_get_snippet(file, 2, &length);
    TEST_ASSERT_NOT_NULL(snippet, "second snippet not NULL");
    TEST_ASSERT_EQUAL((long)length, 13, "second snippet length correct");
    TEST_ASSERT(strcmp(snippet, "    return 0;") == 0, "second snippet content correct");
    free(snippet);
    
    /* Get third line */
    snippet = source_file_get_snippet(file, 3, &length);
    TEST_ASSERT_NOT_NULL(snippet, "third snippet not NULL");
    TEST_ASSERT_EQUAL((long)length, 1, "third snippet length correct");
    TEST_ASSERT(strcmp(snippet, "}") == 0, "third snippet content correct");
    free(snippet);
    
    /* Invalid line number */
    snippet = source_file_get_snippet(file, 100, &length);
    TEST_ASSERT_NULL(snippet, "invalid line returns NULL");
    TEST_ASSERT_EQUAL((long)length, 0, "invalid line sets length to 0");
    
    source_file_destroy(file);
    remove(test_filename);
    return 1;
}

/* Test: line/column at various offsets */
static int test_source_file_line_column_advanced(void)
{
    const char *test_filename = "/tmp/cforge_test_lines_adv.c";
    const char *test_content = "a\nbc\ndef\n";  /* 4 lines, last is empty */
    
    /* Write test file */
    FILE *fp = fopen(test_filename, "w");
    if (fp == NULL) {
        fprintf(stderr, "  Could not create test file\n");
        return 0;
    }
    fprintf(fp, "%s", test_content);
    fclose(fp);
    
    /* Test line/column calculation */
    source_file_t *file = source_file_create(test_filename);
    if (source_file_load(file) != 0) {
        fprintf(stderr, "  Could not load test file\n");
        return 0;
    }
    
    size_t line, column;
    
    /* Line 1, column 1: 'a' */
    source_file_get_line_column(file, 0, &line, &column);
    TEST_ASSERT_EQUAL(line, 1, "offset 0: line 1");
    TEST_ASSERT_EQUAL(column, 1, "offset 0: column 1");
    
    /* Line 1, column 2: '\n' */
    source_file_get_line_column(file, 1, &line, &column);
    TEST_ASSERT_EQUAL(line, 1, "offset 1: line 1");
    TEST_ASSERT_EQUAL(column, 2, "offset 1: column 2");
    
    /* Line 2, column 1: 'b' */
    source_file_get_line_column(file, 2, &line, &column);
    TEST_ASSERT_EQUAL(line, 2, "offset 2: line 2");
    TEST_ASSERT_EQUAL(column, 1, "offset 2: column 1");
    
    /* Line 2, column 3: '\n' */
    source_file_get_line_column(file, 4, &line, &column);
    TEST_ASSERT_EQUAL(line, 2, "offset 4: line 2");
    TEST_ASSERT_EQUAL(column, 3, "offset 4: column 3");
    
    /* Line 3, column 1: 'd' */
    source_file_get_line_column(file, 5, &line, &column);
    TEST_ASSERT_EQUAL(line, 3, "offset 5: line 3");
    TEST_ASSERT_EQUAL(column, 1, "offset 5: column 1");
    
    source_file_destroy(file);
    remove(test_filename);
    return 1;
}

/* Test: source file with empty lines */
static int test_source_file_empty_lines(void)
{
    const char *test_filename = "/tmp/cforge_test_empty.c";
    const char *test_content = "line1\n\nline3\n";  /* includes empty line */
    
    /* Write test file */
    FILE *fp = fopen(test_filename, "w");
    if (fp == NULL) {
        fprintf(stderr, "  Could not create test file\n");
        return 0;
    }
    fprintf(fp, "%s", test_content);
    fclose(fp);
    
    /* Test snippet extraction with empty line */
    source_file_t *file = source_file_create(test_filename);
    if (source_file_load(file) != 0) {
        fprintf(stderr, "  Could not load test file\n");
        return 0;
    }
    
    TEST_ASSERT_EQUAL(file->num_lines, 3, "correct number of lines including empty");
    
    /* Get first line */
    size_t length;
    char *snippet = source_file_get_snippet(file, 1, &length);
    TEST_ASSERT_EQUAL((long)length, 5, "first line length correct");
    free(snippet);
    
    /* Get empty line */
    snippet = source_file_get_snippet(file, 2, &length);
    TEST_ASSERT_EQUAL((long)length, 0, "empty line has length 0");
    TEST_ASSERT_NOT_NULL(snippet, "empty line snippet not NULL");
    TEST_ASSERT(snippet[0] == '\0', "empty line is empty string");
    free(snippet);
    
    /* Get third line */
    snippet = source_file_get_snippet(file, 3, &length);
    TEST_ASSERT_EQUAL((long)length, 5, "third line length correct");
    free(snippet);
    
    source_file_destroy(file);
    remove(test_filename);
    return 1;
}

/* Main test runner */
int main(void)
{
    printf("\n");
    printf("=====================================\n");
    printf("  CForge Compiler Test Suite\n");
    printf("  Phase 1: Source Manager\n");
    printf("=====================================\n\n");

    /* Run all tests */
    run_test("source_file_create", test_source_file_create);
    run_test("source_file_destroy_null", test_source_file_destroy_null);
    run_test("source_file_load_nonexistent", test_source_file_load_nonexistent);
    run_test("source_file_load_simple", test_source_file_load_simple);
    run_test("source_file_get_line_column", test_source_file_get_line_column);
    run_test("source_file_get_snippet", test_source_file_get_snippet);
    run_test("source_file_line_column_advanced", test_source_file_line_column_advanced);
    run_test("source_file_empty_lines", test_source_file_empty_lines);

    /* Print summary */
    printf("\n");
    printf("=====================================\n");
    printf("Test Results: %d/%d passed\n", tests_passed, tests_run);
    printf("=====================================\n\n");

    if (tests_failed > 0) {
        fprintf(stderr, "FAILURE: %d test(s) failed\n\n", tests_failed);
        return 1;
    }

    printf("SUCCESS: All tests passed\n\n");
    return 0;
}
