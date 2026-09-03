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

/* ===== PHASE 2: TOKEN SYSTEM TESTS ===== */

/* Test: token creation */
static int test_token_create(void)
{
    source_location_t loc = { .line = 1, .column = 1, .byte_offset = 0 };
    const char *text = "return";
    
    token_t *token = token_create(TOKEN_KW_RETURN, loc, text, 6);
    TEST_ASSERT_NOT_NULL(token, "token created");
    TEST_ASSERT_EQUAL(token->type, TOKEN_KW_RETURN, "token type correct");
    TEST_ASSERT_EQUAL(token->location.line, 1, "token line correct");
    TEST_ASSERT_EQUAL(token->location.column, 1, "token column correct");
    TEST_ASSERT_EQUAL(token->length, 6, "token length correct");
    
    token_destroy(token);
    return 1;
}

/* Test: token destroy handles NULL */
static int test_token_destroy_null(void)
{
    token_destroy(NULL);  /* Should not crash */
    return 1;
}

/* Test: token type to string conversion */
static int test_token_type_to_string(void)
{
    const char *name;
    
    name = token_type_to_string(TOKEN_EOF);
    TEST_ASSERT(strcmp(name, "EOF") == 0, "EOF token name correct");
    
    name = token_type_to_string(TOKEN_KW_RETURN);
    TEST_ASSERT(strcmp(name, "KW_RETURN") == 0, "KW_RETURN token name correct");
    
    name = token_type_to_string(TOKEN_LPAREN);
    TEST_ASSERT(strcmp(name, "LPAREN") == 0, "LPAREN token name correct");
    
    name = token_type_to_string(TOKEN_IDENTIFIER);
    TEST_ASSERT(strcmp(name, "IDENTIFIER") == 0, "IDENTIFIER token name correct");
    
    name = token_type_to_string(TOKEN_TYPE_COUNT + 100);
    TEST_ASSERT(strcmp(name, "UNKNOWN") == 0, "unknown token returns UNKNOWN");
    
    return 1;
}

/* Test: keyword lookup */
static int test_token_lookup_keyword(void)
{
    token_type_t type;
    
    /* Test keywords */
    type = token_lookup_keyword("int", 3);
    TEST_ASSERT_EQUAL(type, TOKEN_KW_INT, "int keyword lookup");
    
    type = token_lookup_keyword("return", 6);
    TEST_ASSERT_EQUAL(type, TOKEN_KW_RETURN, "return keyword lookup");
    
    type = token_lookup_keyword("while", 5);
    TEST_ASSERT_EQUAL(type, TOKEN_KW_WHILE, "while keyword lookup");
    
    type = token_lookup_keyword("struct", 6);
    TEST_ASSERT_EQUAL(type, TOKEN_KW_STRUCT, "struct keyword lookup");
    
    /* Test non-keywords (should return IDENTIFIER) */
    type = token_lookup_keyword("main", 4);
    TEST_ASSERT_EQUAL(type, TOKEN_IDENTIFIER, "non-keyword returns IDENTIFIER");
    
    type = token_lookup_keyword("x", 1);
    TEST_ASSERT_EQUAL(type, TOKEN_IDENTIFIER, "single char identifier");
    
    /* Test NULL/empty */
    type = token_lookup_keyword(NULL, 0);
    TEST_ASSERT_EQUAL(type, TOKEN_IDENTIFIER, "NULL text returns IDENTIFIER");
    
    type = token_lookup_keyword("int", 0);
    TEST_ASSERT_EQUAL(type, TOKEN_IDENTIFIER, "zero length returns IDENTIFIER");
    
    return 1;
}

/* Test: keyword lookup case sensitive */
static int test_token_lookup_keyword_case_sensitive(void)
{
    token_type_t type;
    
    /* Keywords are lowercase */
    type = token_lookup_keyword("INT", 3);
    TEST_ASSERT_EQUAL(type, TOKEN_IDENTIFIER, "INT (uppercase) not a keyword");
    
    type = token_lookup_keyword("Return", 6);
    TEST_ASSERT_EQUAL(type, TOKEN_IDENTIFIER, "Return (mixed case) not a keyword");
    
    return 1;
}

/* Test: all keywords are recognized */
static int test_token_all_keywords(void)
{
    struct {
        const char *text;
        size_t length;
        token_type_t expected;
    } keywords[] = {
        { "int", 3, TOKEN_KW_INT },
        { "char", 4, TOKEN_KW_CHAR },
        { "void", 4, TOKEN_KW_VOID },
        { "return", 6, TOKEN_KW_RETURN },
        { "if", 2, TOKEN_KW_IF },
        { "else", 4, TOKEN_KW_ELSE },
        { "while", 5, TOKEN_KW_WHILE },
        { "for", 3, TOKEN_KW_FOR },
        { "break", 5, TOKEN_KW_BREAK },
        { "continue", 8, TOKEN_KW_CONTINUE },
        { "struct", 6, TOKEN_KW_STRUCT },
        { "union", 5, TOKEN_KW_UNION },
        { "enum", 4, TOKEN_KW_ENUM },
        { "sizeof", 6, TOKEN_KW_SIZEOF },
        { "typedef", 7, TOKEN_KW_TYPEDEF },
        { "static", 6, TOKEN_KW_STATIC },
        { "extern", 6, TOKEN_KW_EXTERN },
        { "const", 5, TOKEN_KW_CONST },
        { "volatile", 8, TOKEN_KW_VOLATILE },
    };
    
    size_t num_keywords = sizeof(keywords) / sizeof(keywords[0]);
    for (size_t i = 0; i < num_keywords; i++) {
        token_type_t type = token_lookup_keyword(keywords[i].text, keywords[i].length);
        TEST_ASSERT_EQUAL(type, keywords[i].expected, keywords[i].text);
    }
    
    return 1;
}

/* Test: token with various data */
static int test_token_various_data(void)
{
    source_location_t loc1 = { .line = 5, .column = 10, .byte_offset = 42 };
    token_t *token1 = token_create(TOKEN_INT_LITERAL, loc1, "42", 2);
    TEST_ASSERT_NOT_NULL(token1, "integer literal token created");
    TEST_ASSERT_EQUAL(token1->location.line, 5, "line correct");
    TEST_ASSERT_EQUAL(token1->location.column, 10, "column correct");
    token_destroy(token1);
    
    source_location_t loc2 = { .line = 20, .column = 1, .byte_offset = 500 };
    token_t *token2 = token_create(TOKEN_STRING_LITERAL, loc2, "\"hello\"", 7);
    TEST_ASSERT_NOT_NULL(token2, "string literal token created");
    TEST_ASSERT_EQUAL(token2->type, TOKEN_STRING_LITERAL, "string literal type");
    TEST_ASSERT_EQUAL(token2->length, 7, "length correct");
    token_destroy(token2);
    
    return 1;
}

/* Test: token operators */
static int test_token_operators(void)
{
    source_location_t loc = { .line = 1, .column = 1, .byte_offset = 0 };
    
    token_t *plus = token_create(TOKEN_PLUS, loc, "+", 1);
    TEST_ASSERT_EQUAL(plus->type, TOKEN_PLUS, "PLUS token");
    token_destroy(plus);
    
    token_t *eq = token_create(TOKEN_EQ, loc, "==", 2);
    TEST_ASSERT_EQUAL(eq->type, TOKEN_EQ, "EQ token");
    TEST_ASSERT_EQUAL(eq->length, 2, "EQ token length");
    token_destroy(eq);
    
    token_t *lshift = token_create(TOKEN_LSHIFT, loc, "<<", 2);
    TEST_ASSERT_EQUAL(lshift->type, TOKEN_LSHIFT, "LSHIFT token");
    token_destroy(lshift);
    
    token_t *arrow = token_create(TOKEN_ARROW, loc, "->", 2);
    TEST_ASSERT_EQUAL(arrow->type, TOKEN_ARROW, "ARROW token");
    token_destroy(arrow);
    
    return 1;
}

/* Test: token delimiters */
static int test_token_delimiters(void)
{
    source_location_t loc = { .line = 1, .column = 1, .byte_offset = 0 };
    
    token_t *lparen = token_create(TOKEN_LPAREN, loc, "(", 1);
    TEST_ASSERT_EQUAL(lparen->type, TOKEN_LPAREN, "LPAREN token");
    token_destroy(lparen);
    
    token_t *rbrace = token_create(TOKEN_RBRACE, loc, "}", 1);
    TEST_ASSERT_EQUAL(rbrace->type, TOKEN_RBRACE, "RBRACE token");
    token_destroy(rbrace);
    
    token_t *semicolon = token_create(TOKEN_SEMICOLON, loc, ";", 1);
    TEST_ASSERT_EQUAL(semicolon->type, TOKEN_SEMICOLON, "SEMICOLON token");
    token_destroy(semicolon);
    
    return 1;
}

/* ===== PHASE 3: LEXER TESTS ===== */

/* Helper: Create temporary source file for lexer testing */
static source_file_t *test_create_source(const char *filename, const char *content)
{
    FILE *fp = fopen(filename, "w");
    if (fp == NULL) {
        return NULL;
    }
    fprintf(fp, "%s", content);
    fclose(fp);
    
    source_file_t *file = source_file_create(filename);
    if (file == NULL || source_file_load(file) != 0) {
        if (file != NULL) {
            source_file_destroy(file);
        }
        return NULL;
    }
    
    return file;
}

/* Test: lexer creation and destruction */
static int test_lexer_create_destroy(void)
{
    const char *test_filename = "/tmp/cforge_test_lex1.c";
    const char *content = "int x = 42;";
    
    source_file_t *src = test_create_source(test_filename, content);
    TEST_ASSERT_NOT_NULL(src, "source file created");
    
    lexer_t *lexer = lexer_create(src);
    TEST_ASSERT_NOT_NULL(lexer, "lexer created");
    TEST_ASSERT_EQUAL((long)lexer->current_pos, 0, "lexer starts at position 0");
    
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: lexer scans identifier */
static int test_lexer_identifier(void)
{
    const char *test_filename = "/tmp/cforge_test_lex_id.c";
    const char *content = "main";
    
    source_file_t *src = test_create_source(test_filename, content);
    TEST_ASSERT_NOT_NULL(src, "source file created");
    
    lexer_t *lexer = lexer_create(src);
    TEST_ASSERT_NOT_NULL(lexer, "lexer created");
    
    token_t *token = lexer_next_token(lexer);
    TEST_ASSERT_NOT_NULL(token, "token created");
    TEST_ASSERT_EQUAL(token->type, TOKEN_IDENTIFIER, "token type is IDENTIFIER");
    TEST_ASSERT_EQUAL(token->length, 4, "identifier length correct");
    
    token_destroy(token);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: lexer scans keywords */
static int test_lexer_keyword(void)
{
    const char *test_filename = "/tmp/cforge_test_lex_kw.c";
    const char *content = "return";
    
    source_file_t *src = test_create_source(test_filename, content);
    TEST_ASSERT_NOT_NULL(src, "source file created");
    
    lexer_t *lexer = lexer_create(src);
    TEST_ASSERT_NOT_NULL(lexer, "lexer created");
    
    token_t *token = lexer_next_token(lexer);
    TEST_ASSERT_NOT_NULL(token, "token created");
    TEST_ASSERT_EQUAL(token->type, TOKEN_KW_RETURN, "token type is KW_RETURN");
    
    token_destroy(token);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: lexer scans integer literal */
static int test_lexer_integer_literal(void)
{
    const char *test_filename = "/tmp/cforge_test_lex_int.c";
    const char *content = "42";
    
    source_file_t *src = test_create_source(test_filename, content);
    TEST_ASSERT_NOT_NULL(src, "source file created");
    
    lexer_t *lexer = lexer_create(src);
    TEST_ASSERT_NOT_NULL(lexer, "lexer created");
    
    token_t *token = lexer_next_token(lexer);
    TEST_ASSERT_NOT_NULL(token, "token created");
    TEST_ASSERT_EQUAL(token->type, TOKEN_INT_LITERAL, "token type is INT_LITERAL");
    TEST_ASSERT_EQUAL(token->length, 2, "literal length correct");
    
    token_destroy(token);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: lexer scans hex and octal literals */
static int test_lexer_hex_octal_literals(void)
{
    /* Test hex */
    {
        const char *test_filename = "/tmp/cforge_test_lex_hex.c";
        const char *content = "0xFF";
        
        source_file_t *src = test_create_source(test_filename, content);
        TEST_ASSERT_NOT_NULL(src, "hex source file created");
        
        lexer_t *lexer = lexer_create(src);
        token_t *token = lexer_next_token(lexer);
        TEST_ASSERT_EQUAL(token->type, TOKEN_INT_LITERAL, "hex token type");
        TEST_ASSERT_EQUAL(token->length, 4, "hex literal length");
        
        token_destroy(token);
        lexer_destroy(lexer);
        source_file_destroy(src);
        remove(test_filename);
    }
    
    /* Test octal */
    {
        const char *test_filename = "/tmp/cforge_test_lex_oct.c";
        const char *content = "077";
        
        source_file_t *src = test_create_source(test_filename, content);
        TEST_ASSERT_NOT_NULL(src, "octal source file created");
        
        lexer_t *lexer = lexer_create(src);
        token_t *token = lexer_next_token(lexer);
        TEST_ASSERT_EQUAL(token->type, TOKEN_INT_LITERAL, "octal token type");
        TEST_ASSERT_EQUAL(token->length, 3, "octal literal length");
        
        token_destroy(token);
        lexer_destroy(lexer);
        source_file_destroy(src);
        remove(test_filename);
    }
    
    return 1;
}

/* Test: lexer scans string literal */
static int test_lexer_string_literal(void)
{
    const char *test_filename = "/tmp/cforge_test_lex_str.c";
    const char *content = "\"hello\"";
    
    source_file_t *src = test_create_source(test_filename, content);
    TEST_ASSERT_NOT_NULL(src, "source file created");
    
    lexer_t *lexer = lexer_create(src);
    token_t *token = lexer_next_token(lexer);
    TEST_ASSERT_EQUAL(token->type, TOKEN_STRING_LITERAL, "token type is STRING_LITERAL");
    TEST_ASSERT_EQUAL(token->length, 7, "string literal length");
    
    token_destroy(token);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: lexer scans character literal */
static int test_lexer_char_literal(void)
{
    const char *test_filename = "/tmp/cforge_test_lex_char.c";
    const char *content = "'a'";
    
    source_file_t *src = test_create_source(test_filename, content);
    TEST_ASSERT_NOT_NULL(src, "source file created");
    
    lexer_t *lexer = lexer_create(src);
    token_t *token = lexer_next_token(lexer);
    TEST_ASSERT_EQUAL(token->type, TOKEN_CHAR_LITERAL, "token type is CHAR_LITERAL");
    TEST_ASSERT_EQUAL(token->length, 3, "char literal length");
    
    token_destroy(token);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: lexer scans operators */
static int test_lexer_operators(void)
{
    const char *test_filename = "/tmp/cforge_test_lex_ops.c";
    const char *content = "++ == -> << &&";
    
    source_file_t *src = test_create_source(test_filename, content);
    TEST_ASSERT_NOT_NULL(src, "source file created");
    
    lexer_t *lexer = lexer_create(src);
    
    /* Scan ++ */
    token_t *token = lexer_next_token(lexer);
    TEST_ASSERT_EQUAL(token->type, TOKEN_INCREMENT, "++ operator");
    TEST_ASSERT_EQUAL(token->length, 2, "++ length");
    token_destroy(token);
    
    /* Skip space (returned as NEWLINE or skipped) - just get next token */
    token = lexer_next_token(lexer);
    TEST_ASSERT_EQUAL(token->type, TOKEN_EQ, "== operator");
    token_destroy(token);
    
    /* Get -> */
    token = lexer_next_token(lexer);
    TEST_ASSERT_EQUAL(token->type, TOKEN_ARROW, "-> operator");
    token_destroy(token);
    
    /* Get << */
    token = lexer_next_token(lexer);
    TEST_ASSERT_EQUAL(token->type, TOKEN_LSHIFT, "<< operator");
    token_destroy(token);
    
    /* Get && */
    token = lexer_next_token(lexer);
    TEST_ASSERT_EQUAL(token->type, TOKEN_LOGICAL_AND, "&& operator");
    token_destroy(token);
    
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: lexer scans delimiters */
static int test_lexer_delimiters(void)
{
    const char *test_filename = "/tmp/cforge_test_lex_delim.c";
    const char *content = "(){}[];,";
    
    source_file_t *src = test_create_source(test_filename, content);
    TEST_ASSERT_NOT_NULL(src, "source file created");
    
    lexer_t *lexer = lexer_create(src);
    
    token_type_t expected[] = {
        TOKEN_LPAREN, TOKEN_RPAREN, TOKEN_LBRACE, TOKEN_RBRACE,
        TOKEN_LBRACKET, TOKEN_RBRACKET, TOKEN_SEMICOLON, TOKEN_COMMA
    };
    
    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); i++) {
        token_t *token = lexer_next_token(lexer);
        TEST_ASSERT_EQUAL(token->type, expected[i], "delimiter type correct");
        token_destroy(token);
    }
    
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: lexer skips line comments */
static int test_lexer_line_comment(void)
{
    const char *test_filename = "/tmp/cforge_test_lex_lc.c";
    const char *content = "int // comment\nx";
    
    source_file_t *src = test_create_source(test_filename, content);
    TEST_ASSERT_NOT_NULL(src, "source file created");
    
    lexer_t *lexer = lexer_create(src);
    
    token_t *token = lexer_next_token(lexer);
    TEST_ASSERT_EQUAL(token->type, TOKEN_KW_INT, "keyword before comment");
    token_destroy(token);
    
    token = lexer_next_token(lexer);
    TEST_ASSERT_EQUAL(token->type, TOKEN_NEWLINE, "newline after comment");
    token_destroy(token);
    
    token = lexer_next_token(lexer);
    TEST_ASSERT_EQUAL(token->type, TOKEN_IDENTIFIER, "identifier after newline");
    token_destroy(token);
    
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: lexer skips block comments */
static int test_lexer_block_comment(void)
{
    const char *test_filename = "/tmp/cforge_test_lex_bc.c";
    const char *content = "int /* comment */ x";
    
    source_file_t *src = test_create_source(test_filename, content);
    TEST_ASSERT_NOT_NULL(src, "source file created");
    
    lexer_t *lexer = lexer_create(src);
    
    token_t *token = lexer_next_token(lexer);
    TEST_ASSERT_EQUAL(token->type, TOKEN_KW_INT, "keyword before comment");
    token_destroy(token);
    
    token = lexer_next_token(lexer);
    TEST_ASSERT_EQUAL(token->type, TOKEN_IDENTIFIER, "identifier after comment");
    token_destroy(token);
    
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: lexer EOF detection */
static int test_lexer_eof(void)
{
    const char *test_filename = "/tmp/cforge_test_lex_eof.c";
    const char *content = "x";
    
    source_file_t *src = test_create_source(test_filename, content);
    TEST_ASSERT_NOT_NULL(src, "source file created");
    
    lexer_t *lexer = lexer_create(src);
    TEST_ASSERT_EQUAL(lexer_eof(lexer), 0, "not EOF at start");
    
    token_t *token = lexer_next_token(lexer);
    TEST_ASSERT_EQUAL(token->type, TOKEN_IDENTIFIER, "scanned identifier");
    token_destroy(token);
    
    token = lexer_next_token(lexer);
    TEST_ASSERT_EQUAL(token->type, TOKEN_EOF, "EOF token");
    TEST_ASSERT_EQUAL(lexer_eof(lexer), 1, "EOF detected");
    token_destroy(token);
    
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: lexer sequence of tokens */
static int test_lexer_token_sequence(void)
{
    const char *test_filename = "/tmp/cforge_test_lex_seq.c";
    const char *content = "int main() { return 0; }";
    
    source_file_t *src = test_create_source(test_filename, content);
    TEST_ASSERT_NOT_NULL(src, "source file created");
    
    lexer_t *lexer = lexer_create(src);
    
    token_type_t expected[] = {
        TOKEN_KW_INT, TOKEN_IDENTIFIER, TOKEN_LPAREN, TOKEN_RPAREN,
        TOKEN_LBRACE, TOKEN_KW_RETURN, TOKEN_INT_LITERAL, TOKEN_SEMICOLON,
        TOKEN_RBRACE, TOKEN_EOF
    };
    
    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); i++) {
        token_t *token = lexer_next_token(lexer);
        TEST_ASSERT_EQUAL(token->type, expected[i], "token sequence correct");
        token_destroy(token);
    }
    
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* ===== PHASE 4: AST FOUNDATION TESTS ===== */

/* Test: AST node creation - identifier */
static int test_ast_create_identifier(void)
{
    source_location_t loc = { .line = 1, .column = 1, .byte_offset = 0 };
    ast_node_t *node = ast_create_identifier("x", 1, loc);
    TEST_ASSERT_NOT_NULL(node, "identifier created");
    TEST_ASSERT_EQUAL(node->kind, AST_IDENTIFIER, "kind is IDENTIFIER");
    TEST_ASSERT_EQUAL(node->data.identifier.name_length, 1, "name length correct");
    ast_destroy(node);
    return 1;
}

/* Test: AST node creation - int literal */
static int test_ast_create_int_literal(void)
{
    source_location_t loc = { .line = 1, .column = 1, .byte_offset = 0 };
    ast_node_t *node = ast_create_int_literal(42, "42", 2, loc);
    TEST_ASSERT_NOT_NULL(node, "int literal created");
    TEST_ASSERT_EQUAL(node->kind, AST_INT_LITERAL, "kind is INT_LITERAL");
    TEST_ASSERT_EQUAL(node->data.int_literal.value, 42, "value correct");
    ast_destroy(node);
    return 1;
}

/* Test: AST node creation - binary expression */
static int test_ast_create_binary_expr(void)
{
    source_location_t loc = { .line = 1, .column = 1, .byte_offset = 0 };
    ast_node_t *left = ast_create_int_literal(1, "1", 1, loc);
    ast_node_t *right = ast_create_int_literal(2, "2", 1, loc);
    ast_node_t *expr = ast_create_binary_expr(left, right, TOKEN_PLUS, loc);
    
    TEST_ASSERT_NOT_NULL(expr, "binary expr created");
    TEST_ASSERT_EQUAL(expr->kind, AST_BINARY_EXPR, "kind is BINARY_EXPR");
    TEST_ASSERT_EQUAL(expr->data.binary_expr.operator, TOKEN_PLUS, "operator correct");
    
    ast_destroy(expr);
    return 1;
}

/* Test: AST node creation - function declaration */
static int test_ast_create_function_decl(void)
{
    source_location_t loc = { .line = 1, .column = 1, .byte_offset = 0 };
    ast_node_t *func = ast_create_function_decl("main", 4, TYPE_INT, loc);
    
    TEST_ASSERT_NOT_NULL(func, "function decl created");
    TEST_ASSERT_EQUAL(func->kind, AST_FUNCTION_DECL, "kind is FUNCTION_DECL");
    TEST_ASSERT_EQUAL(func->data.function_decl.return_type, TYPE_INT, "return type correct");
    
    ast_destroy(func);
    return 1;
}

/* Test: AST node creation - compound statement */
static int test_ast_create_compound_stmt(void)
{
    source_location_t loc = { .line = 1, .column = 1, .byte_offset = 0 };
    ast_node_t *compound = ast_create_compound_stmt();
    TEST_ASSERT_NOT_NULL(compound, "compound stmt created");
    TEST_ASSERT_EQUAL(compound->kind, AST_COMPOUND_STMT, "kind is COMPOUND_STMT");
    TEST_ASSERT_EQUAL(compound->data.compound_stmt.num_statements, 0, "initially empty");
    
    /* Add a statement */
    ast_node_t *stmt = ast_create_expr_stmt(ast_create_int_literal(42, "42", 2, loc));
    ast_add_statement(compound, stmt);
    TEST_ASSERT_EQUAL(compound->data.compound_stmt.num_statements, 1, "statement added");
    
    ast_destroy(compound);
    return 1;
}

/* Test: AST node creation - return statement */
static int test_ast_create_return_stmt(void)
{
    source_location_t loc = { .line = 1, .column = 1, .byte_offset = 0 };
    ast_node_t *ret_value = ast_create_int_literal(0, "0", 1, loc);
    ast_node_t *ret_stmt = ast_create_return_stmt(ret_value, loc);
    
    TEST_ASSERT_NOT_NULL(ret_stmt, "return stmt created");
    TEST_ASSERT_EQUAL(ret_stmt->kind, AST_RETURN_STMT, "kind is RETURN_STMT");
    
    ast_destroy(ret_stmt);
    return 1;
}

/* Test: AST node creation - if statement */
static int test_ast_create_if_stmt(void)
{
    source_location_t loc = { .line = 1, .column = 1, .byte_offset = 0 };
    ast_node_t *cond = ast_create_identifier("x", 1, loc);
    ast_node_t *then_stmt = ast_create_expr_stmt(ast_create_int_literal(1, "1", 1, loc));
    ast_node_t *if_stmt = ast_create_if_stmt(cond, then_stmt, NULL);
    
    TEST_ASSERT_NOT_NULL(if_stmt, "if stmt created");
    TEST_ASSERT_EQUAL(if_stmt->kind, AST_IF_STMT, "kind is IF_STMT");
    TEST_ASSERT_EQUAL(if_stmt->data.if_stmt.else_stmt, NULL, "no else clause");
    
    ast_destroy(if_stmt);
    return 1;
}

/* Test: AST node creation - variable declaration */
static int test_ast_create_var_decl(void)
{
    source_location_t loc = { .line = 1, .column = 1, .byte_offset = 0 };
    ast_node_t *var = ast_create_var_decl("x", 1, TYPE_INT, loc);
    
    TEST_ASSERT_NOT_NULL(var, "var decl created");
    TEST_ASSERT_EQUAL(var->kind, AST_VAR_DECL, "kind is VAR_DECL");
    TEST_ASSERT_EQUAL(var->data.var_decl.type, TYPE_INT, "type correct");
    
    ast_destroy(var);
    return 1;
}

/* Test: AST translation unit */
static int test_ast_translation_unit(void)
{
    source_location_t loc = { .line = 1, .column = 1, .byte_offset = 0 };
    ast_node_t *tu = ast_create_translation_unit();
    
    TEST_ASSERT_NOT_NULL(tu, "translation unit created");
    TEST_ASSERT_EQUAL(tu->kind, AST_TRANSLATION_UNIT, "kind is TRANSLATION_UNIT");
    TEST_ASSERT_EQUAL(tu->data.translation_unit.num_declarations, 0, "initially empty");
    
    /* Add a function declaration */
    ast_node_t *func = ast_create_function_decl("main", 4, TYPE_INT, loc);
    ast_add_declaration(tu, func);
    TEST_ASSERT_EQUAL(tu->data.translation_unit.num_declarations, 1, "declaration added");
    
    ast_destroy(tu);
    return 1;
}

/* Test: AST function with parameters */
static int test_ast_function_parameters(void)
{
    source_location_t loc = { .line = 1, .column = 1, .byte_offset = 0 };
    ast_node_t *func = ast_create_function_decl("add", 3, TYPE_INT, loc);
    
    TEST_ASSERT_EQUAL(func->data.function_decl.parameters.num_params, 0, "initially no params");
    
    ast_add_parameter(func, "a", 1, TYPE_INT);
    ast_add_parameter(func, "b", 1, TYPE_INT);
    
    TEST_ASSERT_EQUAL(func->data.function_decl.parameters.num_params, 2, "params added");
    
    ast_destroy(func);
    return 1;
}

/* Test: AST function call expression */
static int test_ast_call_expr(void)
{
    source_location_t loc = { .line = 1, .column = 1, .byte_offset = 0 };
    ast_node_t *func_id = ast_create_identifier("printf", 6, loc);
    ast_node_t *call = ast_create_call_expr(func_id, loc);
    
    TEST_ASSERT_NOT_NULL(call, "call expr created");
    TEST_ASSERT_EQUAL(call->kind, AST_CALL_EXPR, "kind is CALL_EXPR");
    TEST_ASSERT_EQUAL(call->data.call_expr.num_arguments, 0, "initially no args");
    
    /* Add arguments */
    ast_add_argument(call, ast_create_identifier("x", 1, loc));
    TEST_ASSERT_EQUAL(call->data.call_expr.num_arguments, 1, "argument added");
    
    ast_destroy(call);
    return 1;
}

/* Test: AST unary expression */
static int test_ast_unary_expr(void)
{
    source_location_t loc = { .line = 1, .column = 1, .byte_offset = 0 };
    ast_node_t *operand = ast_create_identifier("x", 1, loc);
    ast_node_t *unary = ast_create_unary_expr(operand, TOKEN_LOGICAL_NOT, 0, loc);
    
    TEST_ASSERT_NOT_NULL(unary, "unary expr created");
    TEST_ASSERT_EQUAL(unary->kind, AST_UNARY_EXPR, "kind is UNARY_EXPR");
    TEST_ASSERT_EQUAL(unary->data.unary_expr.operator, TOKEN_LOGICAL_NOT, "operator correct");
    TEST_ASSERT_EQUAL(unary->data.unary_expr.is_postfix, 0, "prefix unary");
    
    ast_destroy(unary);
    return 1;
}

/* Test: AST while loop */
static int test_ast_while_stmt(void)
{
    source_location_t loc = { .line = 1, .column = 1, .byte_offset = 0 };
    ast_node_t *cond = ast_create_identifier("x", 1, loc);
    ast_node_t *body = ast_create_compound_stmt();
    ast_node_t *while_stmt = ast_create_while_stmt(cond, body);
    
    TEST_ASSERT_NOT_NULL(while_stmt, "while stmt created");
    TEST_ASSERT_EQUAL(while_stmt->kind, AST_WHILE_STMT, "kind is WHILE_STMT");
    
    ast_destroy(while_stmt);
    return 1;
}

/* Test: AST for loop */
static int test_ast_for_stmt(void)
{
    source_location_t loc = { .line = 1, .column = 1, .byte_offset = 0 };
    ast_node_t *init = ast_create_var_decl("i", 1, TYPE_INT, loc);
    ast_node_t *cond = ast_create_identifier("i", 1, loc);
    ast_node_t *update = ast_create_unary_expr(ast_create_identifier("i", 1, loc), TOKEN_INCREMENT, 1, loc);
    ast_node_t *body = ast_create_compound_stmt();
    ast_node_t *for_stmt = ast_create_for_stmt(init, cond, update, body);
    
    TEST_ASSERT_NOT_NULL(for_stmt, "for stmt created");
    TEST_ASSERT_EQUAL(for_stmt->kind, AST_FOR_STMT, "kind is FOR_STMT");
    
    ast_destroy(for_stmt);
    return 1;
}

/* Test: AST string literal */
static int test_ast_string_literal(void)
{
    source_location_t loc = { .line = 1, .column = 1, .byte_offset = 0 };
    ast_node_t *str = ast_create_string_literal("hello", 5, "\"hello\"", 7, loc);
    
    TEST_ASSERT_NOT_NULL(str, "string literal created");
    TEST_ASSERT_EQUAL(str->kind, AST_STRING_LITERAL, "kind is STRING_LITERAL");
    TEST_ASSERT_EQUAL(str->data.string_literal.length, 5, "string length");
    
    ast_destroy(str);
    return 1;
}

/* Test: AST cast expression */
static int test_ast_cast_expr(void)
{
    source_location_t loc = { .line = 1, .column = 1, .byte_offset = 0 };
    ast_node_t *operand = ast_create_identifier("x", 1, loc);
    ast_node_t *cast = ast_create_cast_expr(TYPE_INT, 0, operand, loc);
    
    TEST_ASSERT_NOT_NULL(cast, "cast expr created");
    TEST_ASSERT_EQUAL(cast->kind, AST_CAST_EXPR, "kind is CAST_EXPR");
    
    ast_destroy(cast);
    return 1;
}

/* Test: AST member access */
static int test_ast_member_expr(void)
{
    source_location_t loc = { .line = 1, .column = 1, .byte_offset = 0 };
    ast_node_t *obj = ast_create_identifier("point", 5, loc);
    ast_node_t *member = ast_create_member_expr(obj, "x", 1, 0, loc);
    
    TEST_ASSERT_NOT_NULL(member, "member expr created");
    TEST_ASSERT_EQUAL(member->kind, AST_MEMBER_EXPR, "kind is MEMBER_EXPR");
    TEST_ASSERT_EQUAL(member->data.member_expr.is_arrow, 0, "dot access");
    
    ast_destroy(member);
    return 1;
}

/* Test: AST array subscript */
static int test_ast_subscript_expr(void)
{
    source_location_t loc = { .line = 1, .column = 1, .byte_offset = 0 };
    ast_node_t *array = ast_create_identifier("arr", 3, loc);
    ast_node_t *index = ast_create_int_literal(0, "0", 1, loc);
    ast_node_t *subscript = ast_create_subscript_expr(array, index, loc);
    
    TEST_ASSERT_NOT_NULL(subscript, "subscript expr created");
    TEST_ASSERT_EQUAL(subscript->kind, AST_SUBSCRIPT_EXPR, "kind is SUBSCRIPT_EXPR");
    
    ast_destroy(subscript);
    return 1;
}

/* Test: AST char literal */
static int test_ast_char_literal(void)
{
    source_location_t loc = { .line = 1, .column = 1, .byte_offset = 0 };
    ast_node_t *ch = ast_create_char_literal('x', "'x'", 3, loc);
    
    TEST_ASSERT_NOT_NULL(ch, "char literal created");
    TEST_ASSERT_EQUAL(ch->kind, AST_CHAR_LITERAL, "kind is CHAR_LITERAL");
    TEST_ASSERT_EQUAL(ch->data.char_literal.value, 'x', "char value");
    
    ast_destroy(ch);
    return 1;
}

/* Test: AST break statement */
static int test_ast_break_stmt(void)
{
    source_location_t loc = { .line = 1, .column = 1, .byte_offset = 0 };
    ast_node_t *brk = ast_create_break_stmt(loc);
    
    TEST_ASSERT_NOT_NULL(brk, "break stmt created");
    TEST_ASSERT_EQUAL(brk->kind, AST_BREAK_STMT, "kind is BREAK_STMT");
    
    ast_destroy(brk);
    return 1;
}

/* Test: AST continue statement */
static int test_ast_continue_stmt(void)
{
    source_location_t loc = { .line = 1, .column = 1, .byte_offset = 0 };
    ast_node_t *cont = ast_create_continue_stmt(loc);
    
    TEST_ASSERT_NOT_NULL(cont, "continue stmt created");
    TEST_ASSERT_EQUAL(cont->kind, AST_CONTINUE_STMT, "kind is CONTINUE_STMT");
    
    ast_destroy(cont);
    return 1;
}

/* ===== PHASE 4: PARSER INFRASTRUCTURE TESTS ===== */

/* Test: Parser creation from lexer */
static int test_parser_create_destroy(void)
{
    const char *test_filename = "/tmp/cforge_test_parser.c";
    const char *content = "int x = 42;";
    
    source_file_t *src = test_create_source(test_filename, content);
    TEST_ASSERT_NOT_NULL(src, "source file created");
    
    lexer_t *lexer = lexer_create(src);
    TEST_ASSERT_NOT_NULL(lexer, "lexer created");
    
    parser_t *parser = parser_create(lexer, src);
    TEST_ASSERT_NOT_NULL(parser, "parser created");
    TEST_ASSERT_EQUAL(parser->had_error, 0, "no initial errors");
    
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parser token peek */
static int test_parser_peek(void)
{
    const char *test_filename = "/tmp/cforge_test_parser_peek.c";
    const char *content = "int";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    token_t *token = parser_peek(parser);
    TEST_ASSERT_NOT_NULL(token, "peek returns token");
    TEST_ASSERT_EQUAL(token->type, TOKEN_KW_INT, "peeked token type correct");
    
    /* Peek should not advance */
    token_t *token2 = parser_peek(parser);
    TEST_ASSERT_EQUAL(token->type, token2->type, "peek non-destructive");
    
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parser token advance */
static int test_parser_advance(void)
{
    const char *test_filename = "/tmp/cforge_test_parser_adv.c";
    const char *content = "int x";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    token_t *token1 = parser_peek(parser);
    TEST_ASSERT_EQUAL(token1->type, TOKEN_KW_INT, "first token is int");
    
    parser_advance(parser);
    token_t *token2 = parser_peek(parser);
    TEST_ASSERT_EQUAL(token2->type, TOKEN_IDENTIFIER, "advanced to identifier");
    
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parser check and match */
static int test_parser_check_match(void)
{
    const char *test_filename = "/tmp/cforge_test_parser_match.c";
    const char *content = "int";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    TEST_ASSERT_EQUAL(parser_check(parser, TOKEN_KW_INT), 1, "check succeeds");
    TEST_ASSERT_EQUAL(parser_match(parser, TOKEN_KW_INT), 1, "match succeeds");
    TEST_ASSERT_EQUAL(parser_check(parser, TOKEN_KW_INT), 0, "check fails after match");
    
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parser EOF detection */
static int test_parser_eof(void)
{
    const char *test_filename = "/tmp/cforge_test_parser_eof.c";
    const char *content = "x";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    TEST_ASSERT_EQUAL(parser_eof(parser), 0, "not at EOF initially");
    
    parser_advance(parser);  /* Skip identifier */
    parser_advance(parser);  /* Skip EOF token */
    
    TEST_ASSERT_EQUAL(parser_eof(parser), 1, "at EOF after all tokens");
    
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parser lookahead */
static int test_parser_lookahead(void)
{
    const char *test_filename = "/tmp/cforge_test_parser_la.c";
    const char *content = "int x = 42";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    token_t *tok0 = parser_peek(parser);
    token_t *tok1 = parser_peek_ahead(parser, 1);
    token_t *tok2 = parser_peek_ahead(parser, 2);
    
    TEST_ASSERT_EQUAL(tok0->type, TOKEN_KW_INT, "token 0 is int");
    TEST_ASSERT_EQUAL(tok1->type, TOKEN_IDENTIFIER, "token 1 is identifier");
    TEST_ASSERT_EQUAL(tok2->type, TOKEN_ASSIGN, "token 2 is assign");
    
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parser error handling */
static int test_parser_error(void)
{
    const char *test_filename = "/tmp/cforge_test_parser_err.c";
    const char *content = "int";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    TEST_ASSERT_EQUAL(parser_had_error(parser), 0, "no error initially");
    
    parser_error(parser, "test error");
    
    TEST_ASSERT_EQUAL(parser_had_error(parser), 1, "error detected");
    
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* ===== PHASE 5: EXPRESSION PARSER TESTS ===== */

/* Test: Parse simple identifier */
static int test_expr_parse_identifier(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_id.c";
    const char *content = "x";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "identifier expression parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_IDENTIFIER, "kind is IDENTIFIER");
    TEST_ASSERT_EQUAL(parser_had_error(parser), 0, "no parse errors");
    
    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parse integer literal */
static int test_expr_parse_int_literal(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_int.c";
    const char *content = "42";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "int literal expression parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_INT_LITERAL, "kind is INT_LITERAL");
    TEST_ASSERT_EQUAL(expr->data.int_literal.value, 42, "value is 42");
    
    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parse simple addition (2 + 3) */
static int test_expr_parse_addition(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_add.c";
    const char *content = "2+3";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "addition expression parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_BINARY_EXPR, "kind is BINARY_EXPR");
    TEST_ASSERT_EQUAL(expr->data.binary_expr.operator, TOKEN_PLUS, "operator is PLUS");
    
    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parse operator precedence (2 + 3 * 4 should be 2 + (3 * 4)) */
static int test_expr_parse_precedence(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_prec.c";
    const char *content = "2+3*4";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "precedence expression parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_BINARY_EXPR, "outer is BINARY_EXPR");
    TEST_ASSERT_EQUAL(expr->data.binary_expr.operator, TOKEN_PLUS, "outer operator is PLUS");
    
    /* Right side should be multiplication */
    ast_node_t *right = expr->data.binary_expr.right;
    TEST_ASSERT_EQUAL(right->kind, AST_BINARY_EXPR, "right is BINARY_EXPR");
    TEST_ASSERT_EQUAL(right->data.binary_expr.operator, TOKEN_STAR, "right operator is STAR");
    
    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parse parenthesized expression */
static int test_expr_parse_parenthesized(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_paren.c";
    const char *content = "(x)";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "parenthesized expression parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_IDENTIFIER, "inner is IDENTIFIER");
    
    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parse unary NOT (!x) */
static int test_expr_parse_unary_not(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_not.c";
    const char *content = "!x";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "unary NOT expression parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_UNARY_EXPR, "kind is UNARY_EXPR");
    TEST_ASSERT_EQUAL(expr->data.unary_expr.operator, TOKEN_LOGICAL_NOT, "operator is NOT");
    
    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parse function call (f()) */
static int test_expr_parse_function_call(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_call.c";
    const char *content = "f()";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "function call expression parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_CALL_EXPR, "kind is CALL_EXPR");
    TEST_ASSERT_EQUAL(expr->data.call_expr.num_arguments, 0, "no arguments");
    
    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parse function call with arguments (f(x, y)) */
static int test_expr_parse_function_call_args(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_call_args.c";
    const char *content = "f(x,y)";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "function call with args parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_CALL_EXPR, "kind is CALL_EXPR");
    TEST_ASSERT_EQUAL(expr->data.call_expr.num_arguments, 2, "2 arguments");
    
    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parse array subscript (arr[i]) */
static int test_expr_parse_subscript(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_sub.c";
    const char *content = "arr[i]";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "subscript expression parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_SUBSCRIPT_EXPR, "kind is SUBSCRIPT_EXPR");
    
    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parse member access (obj.x) */
static int test_expr_parse_member_dot(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_member.c";
    const char *content = "obj.x";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "member access expression parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_MEMBER_EXPR, "kind is MEMBER_EXPR");
    TEST_ASSERT_EQUAL(expr->data.member_expr.is_arrow, 0, "not arrow access");
    
    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parse pointer member access (ptr->x) */
static int test_expr_parse_member_arrow(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_arrow.c";
    const char *content = "ptr->x";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "pointer member access parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_MEMBER_EXPR, "kind is MEMBER_EXPR");
    TEST_ASSERT_EQUAL(expr->data.member_expr.is_arrow, 1, "is arrow access");
    
    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parse string literal */
static int test_expr_parse_string_literal(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_str.c";
    const char *content = "\"hello\"";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "string literal expression parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_STRING_LITERAL, "kind is STRING_LITERAL");
    
    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parse logical AND (x && y) */
static int test_expr_parse_logical_and(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_and.c";
    const char *content = "x&&y";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "logical AND expression parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_BINARY_EXPR, "kind is BINARY_EXPR");
    TEST_ASSERT_EQUAL(expr->data.binary_expr.operator, TOKEN_LOGICAL_AND, "operator is AND");
    
    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parse logical OR (x || y) */
static int test_expr_parse_logical_or(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_or.c";
    const char *content = "x||y";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "logical OR expression parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_BINARY_EXPR, "kind is BINARY_EXPR");
    TEST_ASSERT_EQUAL(expr->data.binary_expr.operator, TOKEN_LOGICAL_OR, "operator is OR");
    
    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parse equality operator (x == y) */
static int test_expr_parse_equality(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_eq.c";
    const char *content = "x==y";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "equality expression parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_BINARY_EXPR, "kind is BINARY_EXPR");
    TEST_ASSERT_EQUAL(expr->data.binary_expr.operator, TOKEN_EQ, "operator is EQUAL");
    
    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parse relational operator (x < y) */
static int test_expr_parse_relational(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_rel.c";
    const char *content = "x<y";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "relational expression parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_BINARY_EXPR, "kind is BINARY_EXPR");
    TEST_ASSERT_EQUAL(expr->data.binary_expr.operator, TOKEN_LT, "operator is LESS");
    
    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parse unary minus (-x) */
static int test_expr_parse_unary_minus(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_uminus.c";
    const char *content = "-x";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "unary minus expression parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_UNARY_EXPR, "kind is UNARY_EXPR");
    TEST_ASSERT_EQUAL(expr->data.unary_expr.operator, TOKEN_MINUS, "operator is MINUS");
    
    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parse postfix increment (x++) */
static int test_expr_parse_postfix_increment(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_postinc.c";
    const char *content = "x++";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "postfix increment expression parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_UNARY_EXPR, "kind is UNARY_EXPR");
    TEST_ASSERT_EQUAL(expr->data.unary_expr.is_postfix, 1, "is postfix");
    
    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parse complex expression (1 + 2 * (3 - 4)) */
static int test_expr_parse_complex(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_complex.c";
    const char *content = "1+2*(3-4)";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "complex expression parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_BINARY_EXPR, "outer is BINARY_EXPR");
    TEST_ASSERT_EQUAL(expr->data.binary_expr.operator, TOKEN_PLUS, "outer operator is PLUS");
    
    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parse chained member access (obj.x.y) */
static int test_expr_parse_chained_member(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_chain.c";
    const char *content = "obj.x.y";
    
    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);
    
    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "chained member access parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_MEMBER_EXPR, "kind is MEMBER_EXPR");
    
    /* Inner should also be member access */
    ast_node_t *inner = expr->data.member_expr.object;
    TEST_ASSERT_EQUAL(inner->kind, AST_MEMBER_EXPR, "inner is MEMBER_EXPR");
    
    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* ===== PHASE 6a: ASSIGNMENT EXPRESSION TESTS ===== */

/* Test: Parse simple assignment (x = 1) */
static int test_expr_parse_assign(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_assign.c";
    const char *content = "x=1";

    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);

    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "assignment expression parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_BINARY_EXPR, "kind is BINARY_EXPR");
    TEST_ASSERT_EQUAL(expr->data.binary_expr.operator, TOKEN_ASSIGN, "operator is ASSIGN");
    TEST_ASSERT_EQUAL(expr->data.binary_expr.left->kind, AST_IDENTIFIER, "LHS is IDENTIFIER");
    TEST_ASSERT_EQUAL(expr->data.binary_expr.right->kind, AST_INT_LITERAL, "RHS is INT_LITERAL");
    TEST_ASSERT_EQUAL(expr->data.binary_expr.right->data.int_literal.value, 1, "RHS value is 1");
    TEST_ASSERT_EQUAL(parser_had_error(parser), 0, "no parse errors");

    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parse plus-assign (x += 2) */
static int test_expr_parse_plus_assign(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_plus_assign.c";
    const char *content = "x+=2";

    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);

    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "plus-assign expression parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_BINARY_EXPR, "kind is BINARY_EXPR");
    TEST_ASSERT_EQUAL(expr->data.binary_expr.operator, TOKEN_PLUS_ASSIGN, "operator is PLUS_ASSIGN");
    TEST_ASSERT_EQUAL(expr->data.binary_expr.right->data.int_literal.value, 2, "RHS value is 2");

    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parse minus-assign (x -= 2) */
static int test_expr_parse_minus_assign(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_minus_assign.c";
    const char *content = "x-=2";

    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);

    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "minus-assign expression parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_BINARY_EXPR, "kind is BINARY_EXPR");
    TEST_ASSERT_EQUAL(expr->data.binary_expr.operator, TOKEN_MINUS_ASSIGN, "operator is MINUS_ASSIGN");
    TEST_ASSERT_EQUAL(expr->data.binary_expr.right->data.int_literal.value, 2, "RHS value is 2");

    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parse star-assign (x *= 2) */
static int test_expr_parse_star_assign(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_star_assign.c";
    const char *content = "x*=2";

    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);

    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "star-assign expression parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_BINARY_EXPR, "kind is BINARY_EXPR");
    TEST_ASSERT_EQUAL(expr->data.binary_expr.operator, TOKEN_STAR_ASSIGN, "operator is STAR_ASSIGN");
    TEST_ASSERT_EQUAL(expr->data.binary_expr.right->data.int_literal.value, 2, "RHS value is 2");

    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parse slash-assign (x /= 2) */
static int test_expr_parse_slash_assign(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_slash_assign.c";
    const char *content = "x/=2";

    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);

    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "slash-assign expression parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_BINARY_EXPR, "kind is BINARY_EXPR");
    TEST_ASSERT_EQUAL(expr->data.binary_expr.operator, TOKEN_SLASH_ASSIGN, "operator is SLASH_ASSIGN");
    TEST_ASSERT_EQUAL(expr->data.binary_expr.right->data.int_literal.value, 2, "RHS value is 2");

    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Parse chained assignment right-associatively (a = b = c) */
static int test_expr_parse_assign_chain(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_assign_chain.c";
    const char *content = "a=b=c";

    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);

    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "chained assignment parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_BINARY_EXPR, "outer is BINARY_EXPR");
    TEST_ASSERT_EQUAL(expr->data.binary_expr.operator, TOKEN_ASSIGN, "outer operator is ASSIGN");
    TEST_ASSERT_EQUAL(expr->data.binary_expr.left->kind, AST_IDENTIFIER, "outer LHS is IDENTIFIER");

    ast_node_t *right = expr->data.binary_expr.right;
    TEST_ASSERT_EQUAL(right->kind, AST_BINARY_EXPR, "RHS is BINARY_EXPR (a = (b = c))");
    TEST_ASSERT_EQUAL(right->data.binary_expr.operator, TOKEN_ASSIGN, "inner operator is ASSIGN");
    TEST_ASSERT_EQUAL(right->data.binary_expr.left->kind, AST_IDENTIFIER, "inner LHS is IDENTIFIER");
    TEST_ASSERT_EQUAL(right->data.binary_expr.right->kind, AST_IDENTIFIER, "inner RHS is IDENTIFIER");
    TEST_ASSERT_EQUAL(parser_had_error(parser), 0, "no parse errors");

    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
    remove(test_filename);
    return 1;
}

/* Test: Assignment RHS preserves additive precedence (x = 1 + 2) */
static int test_expr_parse_assign_precedence(void)
{
    const char *test_filename = "/tmp/cforge_test_expr_assign_prec.c";
    const char *content = "x=1+2";

    source_file_t *src = test_create_source(test_filename, content);
    lexer_t *lexer = lexer_create(src);
    parser_t *parser = parser_create(lexer, src);

    ast_node_t *expr = parser_parse_expression(parser);
    TEST_ASSERT_NOT_NULL(expr, "assignment with addition parsed");
    TEST_ASSERT_EQUAL(expr->kind, AST_BINARY_EXPR, "outer is BINARY_EXPR");
    TEST_ASSERT_EQUAL(expr->data.binary_expr.operator, TOKEN_ASSIGN, "outer operator is ASSIGN");
    TEST_ASSERT_EQUAL(expr->data.binary_expr.left->kind, AST_IDENTIFIER, "LHS is IDENTIFIER");

    ast_node_t *right = expr->data.binary_expr.right;
    TEST_ASSERT_EQUAL(right->kind, AST_BINARY_EXPR, "RHS is BINARY_EXPR");
    TEST_ASSERT_EQUAL(right->data.binary_expr.operator, TOKEN_PLUS, "RHS operator is PLUS");
    TEST_ASSERT_EQUAL(right->data.binary_expr.left->kind, AST_INT_LITERAL, "addend left is INT_LITERAL");
    TEST_ASSERT_EQUAL(right->data.binary_expr.right->kind, AST_INT_LITERAL, "addend right is INT_LITERAL");
    TEST_ASSERT_EQUAL(parser_had_error(parser), 0, "no parse errors");

    ast_destroy(expr);
    parser_destroy(parser);
    lexer_destroy(lexer);
    source_file_destroy(src);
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
    printf("  Phase 2: Token System\n");
    printf("  Phase 3: Lexer\n");
    printf("  Phase 4: AST + Parser Infrastructure\n");
    printf("  Phase 5: Expression Parser\n");
    printf("  Phase 6a: Assignment Expressions\n");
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
    
    /* Token system tests */
    run_test("token_create", test_token_create);
    run_test("token_destroy_null", test_token_destroy_null);
    run_test("token_type_to_string", test_token_type_to_string);
    run_test("token_lookup_keyword", test_token_lookup_keyword);
    run_test("token_lookup_keyword_case_sensitive", test_token_lookup_keyword_case_sensitive);
    run_test("token_all_keywords", test_token_all_keywords);
    run_test("token_various_data", test_token_various_data);
    run_test("token_operators", test_token_operators);
    run_test("token_delimiters", test_token_delimiters);
    
    /* Lexer tests */
    run_test("lexer_create_destroy", test_lexer_create_destroy);
    run_test("lexer_identifier", test_lexer_identifier);
    run_test("lexer_keyword", test_lexer_keyword);
    run_test("lexer_integer_literal", test_lexer_integer_literal);
    run_test("lexer_hex_octal_literals", test_lexer_hex_octal_literals);
    run_test("lexer_string_literal", test_lexer_string_literal);
    run_test("lexer_char_literal", test_lexer_char_literal);
    run_test("lexer_operators", test_lexer_operators);
    run_test("lexer_delimiters", test_lexer_delimiters);
    run_test("lexer_line_comment", test_lexer_line_comment);
    run_test("lexer_block_comment", test_lexer_block_comment);
    run_test("lexer_eof", test_lexer_eof);
    run_test("lexer_token_sequence", test_lexer_token_sequence);
    
    /* AST Foundation tests */
    run_test("ast_create_identifier", test_ast_create_identifier);
    run_test("ast_create_int_literal", test_ast_create_int_literal);
    run_test("ast_create_binary_expr", test_ast_create_binary_expr);
    run_test("ast_create_function_decl", test_ast_create_function_decl);
    run_test("ast_create_compound_stmt", test_ast_create_compound_stmt);
    run_test("ast_create_return_stmt", test_ast_create_return_stmt);
    run_test("ast_create_if_stmt", test_ast_create_if_stmt);
    run_test("ast_create_var_decl", test_ast_create_var_decl);
    run_test("ast_translation_unit", test_ast_translation_unit);
    run_test("ast_function_parameters", test_ast_function_parameters);
    run_test("ast_call_expr", test_ast_call_expr);
    run_test("ast_unary_expr", test_ast_unary_expr);
    run_test("ast_while_stmt", test_ast_while_stmt);
    run_test("ast_for_stmt", test_ast_for_stmt);
    run_test("ast_string_literal", test_ast_string_literal);
    run_test("ast_cast_expr", test_ast_cast_expr);
    run_test("ast_member_expr", test_ast_member_expr);
    run_test("ast_subscript_expr", test_ast_subscript_expr);
    run_test("ast_char_literal", test_ast_char_literal);
    run_test("ast_break_stmt", test_ast_break_stmt);
    run_test("ast_continue_stmt", test_ast_continue_stmt);
    
    /* Parser Infrastructure tests */
    run_test("parser_create_destroy", test_parser_create_destroy);
    run_test("parser_peek", test_parser_peek);
    run_test("parser_advance", test_parser_advance);
    run_test("parser_check_match", test_parser_check_match);
    run_test("parser_eof", test_parser_eof);
    run_test("parser_lookahead", test_parser_lookahead);
    run_test("parser_error", test_parser_error);
    
    /* Expression Parser tests */
    run_test("expr_parse_identifier", test_expr_parse_identifier);
    run_test("expr_parse_int_literal", test_expr_parse_int_literal);
    run_test("expr_parse_addition", test_expr_parse_addition);
    run_test("expr_parse_precedence", test_expr_parse_precedence);
    run_test("expr_parse_parenthesized", test_expr_parse_parenthesized);
    run_test("expr_parse_unary_not", test_expr_parse_unary_not);
    run_test("expr_parse_function_call", test_expr_parse_function_call);
    run_test("expr_parse_function_call_args", test_expr_parse_function_call_args);
    run_test("expr_parse_subscript", test_expr_parse_subscript);
    run_test("expr_parse_member_dot", test_expr_parse_member_dot);
    run_test("expr_parse_member_arrow", test_expr_parse_member_arrow);
    run_test("expr_parse_string_literal", test_expr_parse_string_literal);
    run_test("expr_parse_logical_and", test_expr_parse_logical_and);
    run_test("expr_parse_logical_or", test_expr_parse_logical_or);
    run_test("expr_parse_equality", test_expr_parse_equality);
    run_test("expr_parse_relational", test_expr_parse_relational);
    run_test("expr_parse_unary_minus", test_expr_parse_unary_minus);
    run_test("expr_parse_postfix_increment", test_expr_parse_postfix_increment);
    run_test("expr_parse_complex", test_expr_parse_complex);
    run_test("expr_parse_chained_member", test_expr_parse_chained_member);

    /* Assignment expression tests (Phase 6a) */
    run_test("expr_parse_assign", test_expr_parse_assign);
    run_test("expr_parse_plus_assign", test_expr_parse_plus_assign);
    run_test("expr_parse_minus_assign", test_expr_parse_minus_assign);
    run_test("expr_parse_star_assign", test_expr_parse_star_assign);
    run_test("expr_parse_slash_assign", test_expr_parse_slash_assign);
    run_test("expr_parse_assign_chain", test_expr_parse_assign_chain);
    run_test("expr_parse_assign_precedence", test_expr_parse_assign_precedence);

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
