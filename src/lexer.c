#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include "../include/cforge.h"

/* Helper functions for character classification */
static int is_identifier_start(unsigned char c)
{
    return isalpha(c) || c == '_';
}

static int is_identifier_continue(unsigned char c)
{
    return isalnum(c) || c == '_';
}

static int is_digit(unsigned char c)
{
    return c >= '0' && c <= '9';
}

static int is_octal_digit(unsigned char c)
{
    return c >= '0' && c <= '7';
}

static int is_hex_digit(unsigned char c)
{
    return isdigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

/* Get current character without advancing */
static unsigned char lexer_peek(const lexer_t *lexer)
{
    if (lexer->current_pos >= lexer->source->length) {
        return '\0';
    }
    return (unsigned char)lexer->source->contents[lexer->current_pos];
}

/* Peek ahead n characters */
static unsigned char lexer_peek_ahead(const lexer_t *lexer, size_t n)
{
    size_t pos = lexer->current_pos + n;
    if (pos >= lexer->source->length) {
        return '\0';
    }
    return (unsigned char)lexer->source->contents[pos];
}

/* Advance to next character */
static void lexer_advance(lexer_t *lexer)
{
    if (lexer->current_pos < lexer->source->length) {
        lexer->current_pos++;
    }
}

/* Skip whitespace (but not newlines) */
static void lexer_skip_whitespace(lexer_t *lexer)
{
    while (lexer->current_pos < lexer->source->length) {
        unsigned char c = lexer_peek(lexer);
        if (c == ' ' || c == '\t' || c == '\r') {
            lexer_advance(lexer);
        } else {
            break;
        }
    }
}

/* Skip line comment // ... \n */
static void lexer_skip_line_comment(lexer_t *lexer)
{
    /* Skip // */
    lexer_advance(lexer);
    lexer_advance(lexer);
    
    /* Skip until newline or EOF */
    while (lexer->current_pos < lexer->source->length) {
        if (lexer_peek(lexer) == '\n') {
            break;
        }
        lexer_advance(lexer);
    }
}

/* Skip block comment starting with slash-star */
static void lexer_skip_block_comment(lexer_t *lexer)
{
    /* Skip opening slash and star */
    lexer_advance(lexer);
    lexer_advance(lexer);
    
    /* Skip until star-slash or EOF */
    while (lexer->current_pos < lexer->source->length) {
        if (lexer_peek(lexer) == '*' && lexer_peek_ahead(lexer, 1) == '/') {
            lexer_advance(lexer);  /* Skip star */
            lexer_advance(lexer);  /* Skip slash */
            return;
        }
        lexer_advance(lexer);
    }
    
    /* EOF reached without closing comment (error, but don't fail) */
}

/* Scan identifier or keyword */
static token_t *lexer_scan_identifier(lexer_t *lexer)
{
    size_t start = lexer->current_pos;
    
    while (lexer->current_pos < lexer->source->length &&
           is_identifier_continue(lexer_peek(lexer))) {
        lexer_advance(lexer);
    }
    
    size_t length = lexer->current_pos - start;
    const char *text = &lexer->source->contents[start];
    
    /* Get source location */
    size_t line, column;
    source_file_get_line_column(lexer->source, start, &line, &column);
    source_location_t loc = {
        .line = line,
        .column = column,
        .byte_offset = start
    };
    
    /* Look up keyword */
    token_type_t type = token_lookup_keyword(text, length);
    
    return token_create(type, loc, text, length);
}

/* Scan integer literal (decimal, octal, or hex) */
static token_t *lexer_scan_number(lexer_t *lexer)
{
    size_t start = lexer->current_pos;
    
    /* Check for hex (0x) or octal (0) prefix */
    if (lexer_peek(lexer) == '0') {
        lexer_advance(lexer);
        
        if ((lexer_peek(lexer) == 'x' || lexer_peek(lexer) == 'X') &&
            is_hex_digit(lexer_peek_ahead(lexer, 1))) {
            /* Hex literal */
            lexer_advance(lexer);  /* Skip x/X */
            while (lexer->current_pos < lexer->source->length &&
                   is_hex_digit(lexer_peek(lexer))) {
                lexer_advance(lexer);
            }
        } else if (is_octal_digit(lexer_peek(lexer))) {
            /* Octal literal */
            while (lexer->current_pos < lexer->source->length &&
                   is_octal_digit(lexer_peek(lexer))) {
                lexer_advance(lexer);
            }
        } else if (is_digit(lexer_peek(lexer))) {
            /* Invalid: digit after 0 that's not 8 or 9 should have been caught,
               but handle decimal continuation */
            while (lexer->current_pos < lexer->source->length &&
                   is_digit(lexer_peek(lexer))) {
                lexer_advance(lexer);
            }
        }
        /* Otherwise just "0" */
    } else {
        /* Decimal literal */
        while (lexer->current_pos < lexer->source->length &&
               is_digit(lexer_peek(lexer))) {
            lexer_advance(lexer);
        }
    }
    
    size_t length = lexer->current_pos - start;
    const char *text = &lexer->source->contents[start];
    
    /* Get source location */
    size_t line, column;
    source_file_get_line_column(lexer->source, start, &line, &column);
    source_location_t loc = {
        .line = line,
        .column = column,
        .byte_offset = start
    };
    
    return token_create(TOKEN_INT_LITERAL, loc, text, length);
}

/* Scan character literal 'c' */
static token_t *lexer_scan_char_literal(lexer_t *lexer)
{
    size_t start = lexer->current_pos;
    
    /* Get source location */
    size_t line, column;
    source_file_get_line_column(lexer->source, start, &line, &column);
    source_location_t loc = {
        .line = line,
        .column = column,
        .byte_offset = start
    };
    
    lexer_advance(lexer);  /* Skip opening ' */
    
    /* Scan character content */
    if (lexer_peek(lexer) == '\\' && lexer->current_pos + 1 < lexer->source->length) {
        /* Escape sequence */
        lexer_advance(lexer);  /* Skip \ */
        if (lexer->current_pos < lexer->source->length) {
            lexer_advance(lexer);  /* Skip escaped char */
        }
    } else if (lexer->current_pos < lexer->source->length && 
               lexer_peek(lexer) != '\'' && lexer_peek(lexer) != '\n') {
        lexer_advance(lexer);  /* Skip char */
    }
    
    /* Skip closing ' */
    if (lexer_peek(lexer) == '\'') {
        lexer_advance(lexer);
    }
    
    size_t length = lexer->current_pos - start;
    const char *text = &lexer->source->contents[start];
    
    return token_create(TOKEN_CHAR_LITERAL, loc, text, length);
}

/* Scan string literal "..." */
static token_t *lexer_scan_string_literal(lexer_t *lexer)
{
    size_t start = lexer->current_pos;
    
    /* Get source location */
    size_t line, column;
    source_file_get_line_column(lexer->source, start, &line, &column);
    source_location_t loc = {
        .line = line,
        .column = column,
        .byte_offset = start
    };
    
    lexer_advance(lexer);  /* Skip opening " */
    
    /* Scan string content */
    while (lexer->current_pos < lexer->source->length) {
        unsigned char c = lexer_peek(lexer);
        
        if (c == '"') {
            lexer_advance(lexer);  /* Skip closing " */
            break;
        } else if (c == '\\' && lexer->current_pos + 1 < lexer->source->length) {
            /* Escape sequence */
            lexer_advance(lexer);  /* Skip \ */
            lexer_advance(lexer);  /* Skip escaped char */
        } else if (c == '\n') {
            /* Unterminated string (error, but continue) */
            break;
        } else {
            lexer_advance(lexer);
        }
    }
    
    size_t length = lexer->current_pos - start;
    const char *text = &lexer->source->contents[start];
    
    return token_create(TOKEN_STRING_LITERAL, loc, text, length);
}

/* Scan operator or multi-character operator */
static token_t *lexer_scan_operator(lexer_t *lexer)
{
    size_t start = lexer->current_pos;
    unsigned char c = lexer_peek(lexer);
    unsigned char next = lexer_peek_ahead(lexer, 1);
    
    /* Get source location */
    size_t line, column;
    source_file_get_line_column(lexer->source, start, &line, &column);
    source_location_t loc = {
        .line = line,
        .column = column,
        .byte_offset = start
    };
    
    token_type_t type = TOKEN_ERROR;
    size_t length = 1;
    
    /* Multi-character operators */
    if (c == '+' && next == '+') {
        type = TOKEN_INCREMENT;
        length = 2;
    } else if (c == '+' && next == '=') {
        type = TOKEN_PLUS_ASSIGN;
        length = 2;
    } else if (c == '-' && next == '-') {
        type = TOKEN_DECREMENT;
        length = 2;
    } else if (c == '-' && next == '=') {
        type = TOKEN_MINUS_ASSIGN;
        length = 2;
    } else if (c == '-' && next == '>') {
        type = TOKEN_ARROW;
        length = 2;
    } else if (c == '*' && next == '=') {
        type = TOKEN_STAR_ASSIGN;
        length = 2;
    } else if (c == '/' && next == '=') {
        type = TOKEN_SLASH_ASSIGN;
        length = 2;
    } else if (c == '=' && next == '=') {
        type = TOKEN_EQ;
        length = 2;
    } else if (c == '!' && next == '=') {
        type = TOKEN_NEQ;
        length = 2;
    } else if (c == '<' && next == '=') {
        type = TOKEN_LTE;
        length = 2;
    } else if (c == '<' && next == '<') {
        type = TOKEN_LSHIFT;
        length = 2;
    } else if (c == '>' && next == '=') {
        type = TOKEN_GTE;
        length = 2;
    } else if (c == '>' && next == '>') {
        type = TOKEN_RSHIFT;
        length = 2;
    } else if (c == '&' && next == '&') {
        type = TOKEN_LOGICAL_AND;
        length = 2;
    } else if (c == '|' && next == '|') {
        type = TOKEN_LOGICAL_OR;
        length = 2;
    }
    /* Single-character operators */
    else if (c == '+') {
        type = TOKEN_PLUS;
    } else if (c == '-') {
        type = TOKEN_MINUS;
    } else if (c == '*') {
        type = TOKEN_STAR;
    } else if (c == '/') {
        type = TOKEN_SLASH;
    } else if (c == '%') {
        type = TOKEN_PERCENT;
    } else if (c == '=') {
        type = TOKEN_ASSIGN;
    } else if (c == '<') {
        type = TOKEN_LT;
    } else if (c == '>') {
        type = TOKEN_GT;
    } else if (c == '!') {
        type = TOKEN_LOGICAL_NOT;
    } else if (c == '&') {
        type = TOKEN_AMPERSAND;
    } else if (c == '|') {
        type = TOKEN_PIPE;
    } else if (c == '^') {
        type = TOKEN_CARET;
    } else if (c == '~') {
        type = TOKEN_TILDE;
    } else if (c == '?') {
        type = TOKEN_QUESTION;
    } else if (c == ':') {
        type = TOKEN_COLON;
    } else if (c == '.') {
        type = TOKEN_DOT;
    }
    
    lexer->current_pos += length;
    const char *text = &lexer->source->contents[start];
    
    return token_create(type, loc, text, length);
}

/* Scan delimiter */
static token_t *lexer_scan_delimiter(lexer_t *lexer)
{
    size_t start = lexer->current_pos;
    unsigned char c = lexer_peek(lexer);
    
    /* Get source location */
    size_t line, column;
    source_file_get_line_column(lexer->source, start, &line, &column);
    source_location_t loc = {
        .line = line,
        .column = column,
        .byte_offset = start
    };
    
    token_type_t type = TOKEN_ERROR;
    
    if (c == '(') {
        type = TOKEN_LPAREN;
    } else if (c == ')') {
        type = TOKEN_RPAREN;
    } else if (c == '{') {
        type = TOKEN_LBRACE;
    } else if (c == '}') {
        type = TOKEN_RBRACE;
    } else if (c == '[') {
        type = TOKEN_LBRACKET;
    } else if (c == ']') {
        type = TOKEN_RBRACKET;
    } else if (c == ';') {
        type = TOKEN_SEMICOLON;
    } else if (c == ',') {
        type = TOKEN_COMMA;
    }
    
    lexer_advance(lexer);
    const char *text = &lexer->source->contents[start];
    
    return token_create(type, loc, text, 1);
}

/* Create lexer */
lexer_t *lexer_create(const source_file_t *source)
{
    if (source == NULL) {
        return NULL;
    }
    
    lexer_t *lexer = (lexer_t *)malloc(sizeof(lexer_t));
    if (lexer == NULL) {
        return NULL;
    }
    
    lexer->source = source;
    lexer->current_pos = 0;
    lexer->token_start_pos = 0;
    
    return lexer;
}

/* Destroy lexer */
void lexer_destroy(lexer_t *lexer)
{
    if (lexer == NULL) {
        return;
    }
    free(lexer);
}

/* Get next token */
token_t *lexer_next_token(lexer_t *lexer)
{
    if (lexer == NULL || lexer->source == NULL) {
        return NULL;
    }
    
    /* Skip whitespace and comments */
    while (lexer->current_pos < lexer->source->length) {
        unsigned char c = lexer_peek(lexer);
        
        if (c == ' ' || c == '\t' || c == '\r') {
            lexer_skip_whitespace(lexer);
        } else if (c == '/' && lexer_peek_ahead(lexer, 1) == '/') {
            lexer_skip_line_comment(lexer);
        } else if (c == '/' && lexer_peek_ahead(lexer, 1) == '*') {
            lexer_skip_block_comment(lexer);
        } else if (c == '\n') {
            /* Newline token (may be significant for statement separation) */
            size_t line, column;
            source_file_get_line_column(lexer->source, lexer->current_pos, &line, &column);
            source_location_t loc = { .line = line, .column = column, .byte_offset = lexer->current_pos };
            lexer_advance(lexer);
            return token_create(TOKEN_NEWLINE, loc, "\n", 1);
        } else {
            break;
        }
    }
    
    /* Check for EOF */
    if (lexer->current_pos >= lexer->source->length) {
        size_t line, column;
        source_file_get_line_column(lexer->source, lexer->current_pos, &line, &column);
        source_location_t loc = { .line = line, .column = column, .byte_offset = lexer->current_pos };
        return token_create(TOKEN_EOF, loc, "", 0);
    }
    
    unsigned char c = lexer_peek(lexer);
    
    /* Identifier or keyword */
    if (is_identifier_start(c)) {
        return lexer_scan_identifier(lexer);
    }
    
    /* Number literal */
    if (is_digit(c)) {
        return lexer_scan_number(lexer);
    }
    
    /* Character literal */
    if (c == '\'') {
        return lexer_scan_char_literal(lexer);
    }
    
    /* String literal */
    if (c == '"') {
        return lexer_scan_string_literal(lexer);
    }
    
    /* Delimiters */
    if (c == '(' || c == ')' || c == '{' || c == '}' ||
        c == '[' || c == ']' || c == ';' || c == ',') {
        return lexer_scan_delimiter(lexer);
    }
    
    /* Operators */
    if (c == '+' || c == '-' || c == '*' || c == '/' || c == '%' ||
        c == '=' || c == '<' || c == '>' || c == '!' || c == '&' ||
        c == '|' || c == '^' || c == '~' || c == '?' || c == ':' || c == '.') {
        return lexer_scan_operator(lexer);
    }
    
    /* Unknown character - error token */
    size_t line, column;
    source_file_get_line_column(lexer->source, lexer->current_pos, &line, &column);
    source_location_t loc = { .line = line, .column = column, .byte_offset = lexer->current_pos };
    lexer_advance(lexer);
    
    token_t *token = token_create(TOKEN_ERROR, loc, (const char *)&lexer->source->contents[lexer->current_pos - 1], 1);
    if (token != NULL) {
        token->error_msg = "Unknown character";
    }
    return token;
}

/* Peek at next token without consuming it (not implemented - would need buffering) */
void lexer_peek_token(const lexer_t *lexer, token_t *out_token)
{
    (void)lexer;      /* Unused */
    (void)out_token;  /* Unused */
    /* TODO: Implement if needed - requires token buffering */
}

/* Check if at EOF */
int lexer_eof(const lexer_t *lexer)
{
    if (lexer == NULL || lexer->source == NULL) {
        return 1;
    }
    return lexer->current_pos >= lexer->source->length;
}

/* Get current position */
size_t lexer_current_position(const lexer_t *lexer)
{
    if (lexer == NULL) {
        return 0;
    }
    return lexer->current_pos;
}

/* Reset lexer to beginning */
void lexer_reset(lexer_t *lexer)
{
    if (lexer == NULL) {
        return;
    }
    lexer->current_pos = 0;
    lexer->token_start_pos = 0;
}
