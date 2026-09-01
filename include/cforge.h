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

/* ===== Phase 2: Token System ===== */

/* Token types */
typedef enum {
    /* End of file */
    TOKEN_EOF = 0,
    
    /* Literals */
    TOKEN_INT_LITERAL,
    TOKEN_CHAR_LITERAL,
    TOKEN_STRING_LITERAL,
    
    /* Identifiers and keywords */
    TOKEN_IDENTIFIER,
    TOKEN_KEYWORD,
    
    /* Keywords (specific) */
    TOKEN_KW_INT,
    TOKEN_KW_CHAR,
    TOKEN_KW_VOID,
    TOKEN_KW_RETURN,
    TOKEN_KW_IF,
    TOKEN_KW_ELSE,
    TOKEN_KW_WHILE,
    TOKEN_KW_FOR,
    TOKEN_KW_BREAK,
    TOKEN_KW_CONTINUE,
    TOKEN_KW_STRUCT,
    TOKEN_KW_UNION,
    TOKEN_KW_ENUM,
    TOKEN_KW_SIZEOF,
    TOKEN_KW_TYPEDEF,
    TOKEN_KW_STATIC,
    TOKEN_KW_EXTERN,
    TOKEN_KW_CONST,
    TOKEN_KW_VOLATILE,
    
    /* Operators */
    TOKEN_PLUS,             /* + */
    TOKEN_MINUS,            /* - */
    TOKEN_STAR,             /* * */
    TOKEN_SLASH,            /* / */
    TOKEN_PERCENT,          /* % */
    TOKEN_ASSIGN,           /* = */
    TOKEN_PLUS_ASSIGN,      /* += */
    TOKEN_MINUS_ASSIGN,     /* -= */
    TOKEN_STAR_ASSIGN,      /* *= */
    TOKEN_SLASH_ASSIGN,     /* /= */
    TOKEN_EQ,               /* == */
    TOKEN_NEQ,              /* != */
    TOKEN_LT,               /* < */
    TOKEN_LTE,              /* <= */
    TOKEN_GT,               /* > */
    TOKEN_GTE,              /* >= */
    TOKEN_LOGICAL_AND,      /* && */
    TOKEN_LOGICAL_OR,       /* || */
    TOKEN_LOGICAL_NOT,      /* ! */
    TOKEN_AMPERSAND,        /* & */
    TOKEN_PIPE,             /* | */
    TOKEN_CARET,            /* ^ */
    TOKEN_TILDE,            /* ~ */
    TOKEN_LSHIFT,           /* << */
    TOKEN_RSHIFT,           /* >> */
    TOKEN_INCREMENT,        /* ++ */
    TOKEN_DECREMENT,        /* -- */
    TOKEN_ARROW,            /* -> */
    TOKEN_DOT,              /* . */
    TOKEN_QUESTION,         /* ? */
    TOKEN_COLON,            /* : */
    
    /* Delimiters */
    TOKEN_LPAREN,           /* ( */
    TOKEN_RPAREN,           /* ) */
    TOKEN_LBRACE,           /* { */
    TOKEN_RBRACE,           /* } */
    TOKEN_LBRACKET,         /* [ */
    TOKEN_RBRACKET,         /* ] */
    TOKEN_SEMICOLON,        /* ; */
    TOKEN_COMMA,            /* , */
    
    /* Whitespace and comments (may be skipped by lexer) */
    TOKEN_NEWLINE,
    TOKEN_COMMENT,
    
    /* Special */
    TOKEN_ERROR,            /* Lexical error */
    
    TOKEN_TYPE_COUNT        /* Total number of token types */
} token_type_t;

/* Source location */
typedef struct {
    size_t line;
    size_t column;
    size_t byte_offset;
} source_location_t;

/* Token structure */
typedef struct {
    token_type_t type;
    source_location_t location;
    const char *text;       /* Pointer into source buffer */
    size_t length;          /* Length of token text */
    
    /* For error cases */
    const char *error_msg;
} token_t;

/* Token creation and utilities */
token_t *token_create(token_type_t type, source_location_t location,
                      const char *text, size_t length);
void token_destroy(token_t *token);

/* Token type to string conversion */
const char *token_type_to_string(token_type_t type);

/* Token printing for debugging */
void token_print(const token_t *token);
void token_print_debug(const token_t *token);

/* Keyword lookup */
token_type_t token_lookup_keyword(const char *text, size_t length);

/* ===== Phase 3: Lexer ===== */

/* Lexer state machine */
typedef struct {
    const source_file_t *source;    /* Reference to source file */
    size_t current_pos;             /* Current position in source */
    size_t token_start_pos;         /* Start of current token */
} lexer_t;

/* Lexer creation and destruction */
lexer_t *lexer_create(const source_file_t *source);
void lexer_destroy(lexer_t *lexer);

/* Lexer operations */
token_t *lexer_next_token(lexer_t *lexer);
void lexer_peek_token(const lexer_t *lexer, token_t *out_token);

/* Lexer utilities */
int lexer_eof(const lexer_t *lexer);
size_t lexer_current_position(const lexer_t *lexer);
void lexer_reset(lexer_t *lexer);

#endif /* CFORGE_H */
