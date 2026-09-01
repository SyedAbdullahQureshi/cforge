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

/* Main test runner */
int main(void)
{
    printf("\n");
    printf("=====================================\n");
    printf("  CForge Compiler Test Suite\n");
    printf("  Phase 1: Source Manager\n");
    printf("  Phase 2: Token System\n");
    printf("  Phase 3: Lexer\n");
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
