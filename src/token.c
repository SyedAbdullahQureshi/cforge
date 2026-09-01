#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/cforge.h"

/* Keyword lookup table */
typedef struct {
    const char *text;
    size_t length;
    token_type_t type;
} keyword_entry_t;

static const keyword_entry_t KEYWORDS[] = {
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

static const size_t NUM_KEYWORDS = sizeof(KEYWORDS) / sizeof(KEYWORDS[0]);

/* Token type names for debugging */
static const char *TOKEN_NAMES[] = {
    "EOF",
    "INT_LITERAL",
    "CHAR_LITERAL",
    "STRING_LITERAL",
    "IDENTIFIER",
    "KEYWORD",
    "KW_INT",
    "KW_CHAR",
    "KW_VOID",
    "KW_RETURN",
    "KW_IF",
    "KW_ELSE",
    "KW_WHILE",
    "KW_FOR",
    "KW_BREAK",
    "KW_CONTINUE",
    "KW_STRUCT",
    "KW_UNION",
    "KW_ENUM",
    "KW_SIZEOF",
    "KW_TYPEDEF",
    "KW_STATIC",
    "KW_EXTERN",
    "KW_CONST",
    "KW_VOLATILE",
    "PLUS",
    "MINUS",
    "STAR",
    "SLASH",
    "PERCENT",
    "ASSIGN",
    "PLUS_ASSIGN",
    "MINUS_ASSIGN",
    "STAR_ASSIGN",
    "SLASH_ASSIGN",
    "EQ",
    "NEQ",
    "LT",
    "LTE",
    "GT",
    "GTE",
    "LOGICAL_AND",
    "LOGICAL_OR",
    "LOGICAL_NOT",
    "AMPERSAND",
    "PIPE",
    "CARET",
    "TILDE",
    "LSHIFT",
    "RSHIFT",
    "INCREMENT",
    "DECREMENT",
    "ARROW",
    "DOT",
    "QUESTION",
    "COLON",
    "LPAREN",
    "RPAREN",
    "LBRACE",
    "RBRACE",
    "LBRACKET",
    "RBRACKET",
    "SEMICOLON",
    "COMMA",
    "NEWLINE",
    "COMMENT",
    "ERROR",
};

/* Runtime assertion: TOKEN_NAMES must match token_type_t enum */
static void verify_token_names(void)
{
    static int verified = 0;
    if (verified) {
        return;
    }
    
    int actual_count = sizeof(TOKEN_NAMES) / sizeof(TOKEN_NAMES[0]);
    if (actual_count != TOKEN_TYPE_COUNT) {
        fprintf(stderr, "FATAL: TOKEN_NAMES array mismatch\n");
        fprintf(stderr, "  Expected: %d names\n", TOKEN_TYPE_COUNT);
        fprintf(stderr, "  Got: %d names\n", actual_count);
        exit(1);
    }
    
    verified = 1;
}

/* Create a token */
token_t *token_create(token_type_t type, source_location_t location,
                      const char *text, size_t length)
{
    token_t *token = (token_t *)malloc(sizeof(token_t));
    if (token == NULL) {
        return NULL;
    }

    token->type = type;
    token->location = location;
    token->text = text;
    token->length = length;
    token->error_msg = NULL;

    return token;
}

/* Destroy a token */
void token_destroy(token_t *token)
{
    if (token == NULL) {
        return;
    }
    free(token);
}

/* Convert token type to string */
const char *token_type_to_string(token_type_t type)
{
    verify_token_names();
    
    if (type < 0 || type >= TOKEN_TYPE_COUNT) {
        return "UNKNOWN";
    }
    return TOKEN_NAMES[type];
}

/* Print token in human-readable format */
void token_print(const token_t *token)
{
    if (token == NULL) {
        printf("(null token)\n");
        return;
    }

    printf("Token: %s", token_type_to_string(token->type));
    
    if (token->length > 0) {
        printf(" '");
        for (size_t i = 0; i < token->length; i++) {
            printf("%c", token->text[i]);
        }
        printf("'");
    }
    
    printf("\n");
}

/* Print token with full debug information */
void token_print_debug(const token_t *token)
{
    if (token == NULL) {
        printf("(null token)\n");
        return;
    }

    printf("Token {\n");
    printf("  type:   %s\n", token_type_to_string(token->type));
    printf("  text:   '");
    
    for (size_t i = 0; i < token->length; i++) {
        unsigned char c = token->text[i];
        if (c == '\n') {
            printf("\\n");
        } else if (c == '\t') {
            printf("\\t");
        } else if (c == '\r') {
            printf("\\r");
        } else if (c >= 32 && c < 127) {
            printf("%c", c);
        } else {
            printf("\\x%02x", c);
        }
    }
    
    printf("'\n");
    printf("  length: %zu\n", token->length);
    printf("  line:   %zu\n", token->location.line);
    printf("  column: %zu\n", token->location.column);
    printf("  offset: %zu\n", token->location.byte_offset);
    
    if (token->error_msg != NULL) {
        printf("  error:  %s\n", token->error_msg);
    }
    
    printf("}\n");
}

/* Look up keyword and return its token type */
token_type_t token_lookup_keyword(const char *text, size_t length)
{
    if (text == NULL || length == 0) {
        return TOKEN_IDENTIFIER;
    }

    for (size_t i = 0; i < NUM_KEYWORDS; i++) {
        if (KEYWORDS[i].length == length &&
            strncmp(KEYWORDS[i].text, text, length) == 0) {
            return KEYWORDS[i].type;
        }
    }

    return TOKEN_IDENTIFIER;
}
