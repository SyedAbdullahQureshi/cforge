#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/cforge.h"

/* ===== Parser Creation and Destruction ===== */

/* Create parser from lexer token stream */
parser_t *parser_create(const lexer_t *lexer, const source_file_t *source)
{
    if (lexer == NULL || source == NULL) {
        return NULL;
    }
    
    parser_t *parser = (parser_t *)malloc(sizeof(parser_t));
    if (parser == NULL) {
        return NULL;
    }
    
    parser->source = source;
    parser->current_pos = 0;
    parser->had_error = 0;
    parser->error_message = NULL;
    
    /* Collect all tokens from lexer */
    size_t token_capacity = 100;
    parser->tokens = (token_t **)malloc(token_capacity * sizeof(token_t *));
    if (parser->tokens == NULL) {
        free(parser);
        return NULL;
    }
    
    parser->num_tokens = 0;
    lexer_reset((lexer_t *)lexer);  /* Reset lexer to start */
    
    token_t *token;
    while (1) {
        token = lexer_next_token((lexer_t *)lexer);
        if (token == NULL) {
            break;
        }
        
        /* Skip newlines for now (can handle them in Phase 5+ parser) */
        if (token->type == TOKEN_NEWLINE) {
            token_destroy(token);
            continue;
        }
        
        /* Allocate more capacity if needed */
        if (parser->num_tokens >= token_capacity) {
            token_capacity *= 2;
            token_t **new_tokens = (token_t **)realloc(parser->tokens,
                                                        token_capacity * sizeof(token_t *));
            if (new_tokens == NULL) {
                /* Clean up and fail */
                for (size_t i = 0; i < parser->num_tokens; i++) {
                    token_destroy(parser->tokens[i]);
                }
                free(parser->tokens);
                free(parser);
                token_destroy(token);
                return NULL;
            }
            parser->tokens = new_tokens;
        }
        
        parser->tokens[parser->num_tokens++] = token;
        
        if (token->type == TOKEN_EOF) {
            break;
        }
    }
    
    return parser;
}

/* Destroy parser */
void parser_destroy(parser_t *parser)
{
    if (parser == NULL) {
        return;
    }
    
    for (size_t i = 0; i < parser->num_tokens; i++) {
        token_destroy(parser->tokens[i]);
    }
    free(parser->tokens);
    free(parser);
}

/* ===== Token Stream Operations ===== */

/* Get current token without consuming */
token_t *parser_peek(const parser_t *parser)
{
    if (parser == NULL || parser->current_pos >= parser->num_tokens) {
        return NULL;
    }
    return parser->tokens[parser->current_pos];
}

/* Peek ahead n tokens */
token_t *parser_peek_ahead(const parser_t *parser, size_t n)
{
    if (parser == NULL) {
        return NULL;
    }
    
    size_t pos = parser->current_pos + n;
    if (pos >= parser->num_tokens) {
        return NULL;
    }
    
    return parser->tokens[pos];
}

/* Consume and return current token */
token_t *parser_advance(parser_t *parser)
{
    token_t *token = parser_peek(parser);
    if (token != NULL) {
        parser->current_pos++;
    }
    return token;
}

/* Check if current token matches type */
int parser_check(const parser_t *parser, token_type_t type)
{
    token_t *token = parser_peek(parser);
    if (token == NULL) {
        return 0;
    }
    return token->type == type;
}

/* Match and consume token of given type */
int parser_match(parser_t *parser, token_type_t type)
{
    if (!parser_check(parser, type)) {
        return 0;
    }
    parser_advance(parser);
    return 1;
}

/* Check if at end of token stream */
int parser_eof(const parser_t *parser)
{
    if (parser == NULL) {
        return 1;
    }
    
    token_t *token = parser_peek(parser);
    return token == NULL || token->type == TOKEN_EOF;
}

/* ===== Parser Error Handling ===== */

/* Report error at current position */
void parser_error(parser_t *parser, const char *message)
{
    if (parser == NULL || message == NULL) {
        return;
    }
    
    token_t *token = parser_peek(parser);
    if (token != NULL) {
        parser_error_at(parser, token->location, message);
    } else {
        parser->error_message = message;
        parser->had_error = 1;
    }
}

/* Report error at specific location */
void parser_error_at(parser_t *parser, source_location_t location,
                     const char *message)
{
    if (parser == NULL || message == NULL) {
        return;
    }
    
    parser->error_message = message;
    parser->error_location = location;
    parser->had_error = 1;
    
    fprintf(stderr, "Parse error at line %zu, column %zu: %s\n",
            location.line, location.column, message);
}

/* Check if parser encountered error */
int parser_had_error(const parser_t *parser)
{
    if (parser == NULL) {
        return 0;
    }
    return parser->had_error;
}
