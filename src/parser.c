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

/* ===== PHASE 5: Expression Parser ===== */

/* 
 * Recursive descent expression parser with operator precedence.
 * Based on C operator precedence (highest to lowest):
 *   1. Primary: literals, identifiers, (), postfix ++/--, [], ., ->
 *   2. Unary: prefix ++/--, !, ~, -, +, *, &, sizeof
 *   3. Multiplicative: *, /, %
 *   4. Additive: +, -
 *   5. Shift: <<, >>
 *   6. Relational: <, >, <=, >=
 *   7. Equality: ==, !=
 *   8. Bitwise AND: &
 *   9. Bitwise XOR: ^
 *   10. Bitwise OR: |
 *   11. Logical AND: &&
 *   12. Logical OR: ||
 *   13. Assignment: =, +=, -=, *=, /=, %=, etc. (right-associative)
 */

/* Top-level expression parsing (same as assignment for now) */
ast_node_t *parser_parse_expression(parser_t *parser)
{
    if (parser == NULL) {
        return NULL;
    }
    return parser_parse_assignment(parser);
}

/* Assignment expression (lowest precedence, right-associative).
 * LHS is a logical-or expression (conditional expressions not yet implemented).
 * RHS is parsed recursively so a = b = c becomes a = (b = c).
 */
ast_node_t *parser_parse_assignment(parser_t *parser)
{
    if (parser == NULL) {
        return NULL;
    }

    ast_node_t *left = parser_parse_logical_or(parser);
    if (left == NULL) {
        return NULL;
    }

    token_t *token = parser_peek(parser);
    if (token == NULL) {
        return left;
    }

    if (token->type == TOKEN_ASSIGN ||
        token->type == TOKEN_PLUS_ASSIGN ||
        token->type == TOKEN_MINUS_ASSIGN ||
        token->type == TOKEN_STAR_ASSIGN ||
        token->type == TOKEN_SLASH_ASSIGN) {

        source_location_t op_loc = token->location;
        token_type_t op = token->type;
        parser_advance(parser);

        ast_node_t *right = parser_parse_assignment(parser);
        if (right == NULL) {
            parser_error(parser, "Expected expression after assignment operator");
            ast_destroy(left);
            return NULL;
        }

        return ast_create_binary_expr(left, right, op, op_loc);
    }

    return left;
}

/* Logical OR (||) - left-associative */
ast_node_t *parser_parse_logical_or(parser_t *parser)
{
    if (parser == NULL) {
        return NULL;
    }
    
    ast_node_t *left = parser_parse_logical_and(parser);
    if (left == NULL) {
        return NULL;
    }
    
    while (parser_check(parser, TOKEN_LOGICAL_OR)) {
        source_location_t op_loc = parser_peek(parser)->location;
        token_type_t op = parser_peek(parser)->type;
        parser_advance(parser);
        
        ast_node_t *right = parser_parse_logical_and(parser);
        if (right == NULL) {
            parser_error(parser, "Expected expression after ||");
            ast_destroy(left);
            return NULL;
        }
        
        left = ast_create_binary_expr(left, right, op, op_loc);
    }
    
    return left;
}

/* Logical AND (&&) - left-associative */
ast_node_t *parser_parse_logical_and(parser_t *parser)
{
    if (parser == NULL) {
        return NULL;
    }
    
    ast_node_t *left = parser_parse_bitwise_or(parser);
    if (left == NULL) {
        return NULL;
    }
    
    while (parser_check(parser, TOKEN_LOGICAL_AND)) {
        source_location_t op_loc = parser_peek(parser)->location;
        token_type_t op = parser_peek(parser)->type;
        parser_advance(parser);
        
        ast_node_t *right = parser_parse_bitwise_or(parser);
        if (right == NULL) {
            parser_error(parser, "Expected expression after &&");
            ast_destroy(left);
            return NULL;
        }
        
        left = ast_create_binary_expr(left, right, op, op_loc);
    }
    
    return left;
}

/* Bitwise OR (|) - left-associative */
ast_node_t *parser_parse_bitwise_or(parser_t *parser)
{
    if (parser == NULL) {
        return NULL;
    }
    
    ast_node_t *left = parser_parse_bitwise_xor(parser);
    if (left == NULL) {
        return NULL;
    }
    
    while (parser_check(parser, TOKEN_PIPE)) {
        source_location_t op_loc = parser_peek(parser)->location;
        token_type_t op = parser_peek(parser)->type;
        parser_advance(parser);
        
        ast_node_t *right = parser_parse_bitwise_xor(parser);
        if (right == NULL) {
            parser_error(parser, "Expected expression after |");
            ast_destroy(left);
            return NULL;
        }
        
        left = ast_create_binary_expr(left, right, op, op_loc);
    }
    
    return left;
}

/* Bitwise XOR (^) - left-associative */
ast_node_t *parser_parse_bitwise_xor(parser_t *parser)
{
    if (parser == NULL) {
        return NULL;
    }
    
    ast_node_t *left = parser_parse_bitwise_and(parser);
    if (left == NULL) {
        return NULL;
    }
    
    while (parser_check(parser, TOKEN_CARET)) {
        source_location_t op_loc = parser_peek(parser)->location;
        token_type_t op = parser_peek(parser)->type;
        parser_advance(parser);
        
        ast_node_t *right = parser_parse_bitwise_and(parser);
        if (right == NULL) {
            parser_error(parser, "Expected expression after ^");
            ast_destroy(left);
            return NULL;
        }
        
        left = ast_create_binary_expr(left, right, op, op_loc);
    }
    
    return left;
}

/* Bitwise AND (&) - left-associative */
ast_node_t *parser_parse_bitwise_and(parser_t *parser)
{
    if (parser == NULL) {
        return NULL;
    }
    
    ast_node_t *left = parser_parse_equality(parser);
    if (left == NULL) {
        return NULL;
    }
    
    while (parser_check(parser, TOKEN_AMPERSAND)) {
        source_location_t op_loc = parser_peek(parser)->location;
        token_type_t op = parser_peek(parser)->type;
        parser_advance(parser);
        
        ast_node_t *right = parser_parse_equality(parser);
        if (right == NULL) {
            parser_error(parser, "Expected expression after &");
            ast_destroy(left);
            return NULL;
        }
        
        left = ast_create_binary_expr(left, right, op, op_loc);
    }
    
    return left;
}

/* Equality (==, !=) - left-associative */
ast_node_t *parser_parse_equality(parser_t *parser)
{
    if (parser == NULL) {
        return NULL;
    }
    
    ast_node_t *left = parser_parse_relational(parser);
    if (left == NULL) {
        return NULL;
    }
    
    while (parser_check(parser, TOKEN_EQ) || parser_check(parser, TOKEN_NEQ)) {
        source_location_t op_loc = parser_peek(parser)->location;
        token_type_t op = parser_peek(parser)->type;
        parser_advance(parser);
        
        ast_node_t *right = parser_parse_relational(parser);
        if (right == NULL) {
            parser_error(parser, "Expected expression after ==, !=");
            ast_destroy(left);
            return NULL;
        }
        
        left = ast_create_binary_expr(left, right, op, op_loc);
    }
    
    return left;
}

/* Relational (<, >, <=, >=) - left-associative */
ast_node_t *parser_parse_relational(parser_t *parser)
{
    if (parser == NULL) {
        return NULL;
    }
    
    ast_node_t *left = parser_parse_shift(parser);
    if (left == NULL) {
        return NULL;
    }
    
    while (parser_check(parser, TOKEN_LT) || parser_check(parser, TOKEN_GT) ||
           parser_check(parser, TOKEN_LTE) || parser_check(parser, TOKEN_GTE)) {
        source_location_t op_loc = parser_peek(parser)->location;
        token_type_t op = parser_peek(parser)->type;
        parser_advance(parser);
        
        ast_node_t *right = parser_parse_shift(parser);
        if (right == NULL) {
            parser_error(parser, "Expected expression after <, >, <=, >=");
            ast_destroy(left);
            return NULL;
        }
        
        left = ast_create_binary_expr(left, right, op, op_loc);
    }
    
    return left;
}

/* Shift (<<, >>) - left-associative */
ast_node_t *parser_parse_shift(parser_t *parser)
{
    if (parser == NULL) {
        return NULL;
    }
    
    ast_node_t *left = parser_parse_additive(parser);
    if (left == NULL) {
        return NULL;
    }
    
    while (parser_check(parser, TOKEN_LSHIFT) || parser_check(parser, TOKEN_RSHIFT)) {
        source_location_t op_loc = parser_peek(parser)->location;
        token_type_t op = parser_peek(parser)->type;
        parser_advance(parser);
        
        ast_node_t *right = parser_parse_additive(parser);
        if (right == NULL) {
            parser_error(parser, "Expected expression after <<, >>");
            ast_destroy(left);
            return NULL;
        }
        
        left = ast_create_binary_expr(left, right, op, op_loc);
    }
    
    return left;
}

/* Additive (+, -) - left-associative */
ast_node_t *parser_parse_additive(parser_t *parser)
{
    if (parser == NULL) {
        return NULL;
    }
    
    ast_node_t *left = parser_parse_multiplicative(parser);
    if (left == NULL) {
        return NULL;
    }
    
    while (parser_check(parser, TOKEN_PLUS) || parser_check(parser, TOKEN_MINUS)) {
        source_location_t op_loc = parser_peek(parser)->location;
        token_type_t op = parser_peek(parser)->type;
        parser_advance(parser);
        
        ast_node_t *right = parser_parse_multiplicative(parser);
        if (right == NULL) {
            parser_error(parser, "Expected expression after +, -");
            ast_destroy(left);
            return NULL;
        }
        
        left = ast_create_binary_expr(left, right, op, op_loc);
    }
    
    return left;
}

/* Multiplicative (*, /, %) - left-associative */
ast_node_t *parser_parse_multiplicative(parser_t *parser)
{
    if (parser == NULL) {
        return NULL;
    }
    
    ast_node_t *left = parser_parse_unary(parser);
    if (left == NULL) {
        return NULL;
    }
    
    while (parser_check(parser, TOKEN_STAR) || parser_check(parser, TOKEN_SLASH) ||
           parser_check(parser, TOKEN_PERCENT)) {
        source_location_t op_loc = parser_peek(parser)->location;
        token_type_t op = parser_peek(parser)->type;
        parser_advance(parser);
        
        ast_node_t *right = parser_parse_unary(parser);
        if (right == NULL) {
            parser_error(parser, "Expected expression after *, /, %");
            ast_destroy(left);
            return NULL;
        }
        
        left = ast_create_binary_expr(left, right, op, op_loc);
    }
    
    return left;
}

/* Unary (prefix) operators: !, ~, -, +, ++, --, *, &, sizeof */
ast_node_t *parser_parse_unary(parser_t *parser)
{
    if (parser == NULL) {
        return NULL;
    }
    
    token_t *token = parser_peek(parser);
    if (token == NULL) {
        return NULL;
    }
    
    /* Check for prefix unary operators */
    if (token->type == TOKEN_LOGICAL_NOT || token->type == TOKEN_TILDE ||
        token->type == TOKEN_MINUS || token->type == TOKEN_PLUS ||
        token->type == TOKEN_INCREMENT || token->type == TOKEN_DECREMENT ||
        token->type == TOKEN_STAR || token->type == TOKEN_AMPERSAND) {
        
        source_location_t op_loc = token->location;
        token_type_t op = token->type;
        parser_advance(parser);
        
        ast_node_t *operand = parser_parse_unary(parser);
        if (operand == NULL) {
            parser_error(parser, "Expected expression after unary operator");
            return NULL;
        }
        
        return ast_create_unary_expr(operand, op, 0, op_loc);
    }
    
    /* No prefix unary operator, parse postfix */
    return parser_parse_postfix(parser);
}

/* Postfix operators: ++, --, [], ., ->, () */
ast_node_t *parser_parse_postfix(parser_t *parser)
{
    if (parser == NULL) {
        return NULL;
    }
    
    ast_node_t *expr = parser_parse_primary(parser);
    if (expr == NULL) {
        return NULL;
    }
    
    while (1) {
        token_t *token = parser_peek(parser);
        if (token == NULL) {
            break;
        }
        
        if (token->type == TOKEN_INCREMENT || token->type == TOKEN_DECREMENT) {
            /* Postfix ++ or -- */
            source_location_t op_loc = token->location;
            token_type_t op = token->type;
            parser_advance(parser);
            expr = ast_create_unary_expr(expr, op, 1, op_loc);
        }
        else if (token->type == TOKEN_LBRACKET) {
            /* Array subscript: expr[index] */
            parser_advance(parser);
            
            ast_node_t *index = parser_parse_expression(parser);
            if (index == NULL) {
                parser_error(parser, "Expected expression in array subscript");
                ast_destroy(expr);
                return NULL;
            }
            
            if (!parser_match(parser, TOKEN_RBRACKET)) {
                parser_error(parser, "Expected ] after array subscript");
                ast_destroy(expr);
                ast_destroy(index);
                return NULL;
            }
            
            expr = ast_create_subscript_expr(expr, index, token->location);
        }
        else if (token->type == TOKEN_DOT) {
            /* Member access: expr.member */
            parser_advance(parser);
            
            token_t *member_token = parser_peek(parser);
            if (member_token == NULL || member_token->type != TOKEN_IDENTIFIER) {
                parser_error(parser, "Expected member name after .");
                ast_destroy(expr);
                return NULL;
            }
            
            const char *member_name = member_token->text;
            size_t member_len = member_token->length;
            parser_advance(parser);
            
            expr = ast_create_member_expr(expr, member_name, member_len, 0, token->location);
        }
        else if (token->type == TOKEN_ARROW) {
            /* Pointer member access: expr->member */
            parser_advance(parser);
            
            token_t *member_token = parser_peek(parser);
            if (member_token == NULL || member_token->type != TOKEN_IDENTIFIER) {
                parser_error(parser, "Expected member name after ->");
                ast_destroy(expr);
                return NULL;
            }
            
            const char *member_name = member_token->text;
            size_t member_len = member_token->length;
            parser_advance(parser);
            
            expr = ast_create_member_expr(expr, member_name, member_len, 1, token->location);
        }
        else if (token->type == TOKEN_LPAREN) {
            /* Function call: expr(args) */
            parser_advance(parser);
            
            ast_node_t *call = ast_create_call_expr(expr, token->location);
            
            /* Parse arguments until ) */
            if (!parser_check(parser, TOKEN_RPAREN)) {
                while (1) {
                    ast_node_t *arg = parser_parse_expression(parser);
                    if (arg == NULL) {
                        parser_error(parser, "Expected expression as function argument");
                        ast_destroy(call);
                        return NULL;
                    }
                    
                    ast_add_argument(call, arg);
                    
                    if (!parser_check(parser, TOKEN_COMMA)) {
                        break;
                    }
                    parser_advance(parser);  /* Skip comma */
                }
            }
            
            if (!parser_match(parser, TOKEN_RPAREN)) {
                parser_error(parser, "Expected ) after function arguments");
                ast_destroy(call);
                return NULL;
            }
            
            expr = call;
        }
        else {
            /* No more postfix operators */
            break;
        }
    }
    
    return expr;
}

/* Primary expressions: literals, identifiers, parenthesized expressions */
ast_node_t *parser_parse_primary(parser_t *parser)
{
    if (parser == NULL) {
        return NULL;
    }
    
    token_t *token = parser_peek(parser);
    if (token == NULL) {
        parser_error(parser, "Unexpected end of input");
        return NULL;
    }
    
    /* Integer literal */
    if (token->type == TOKEN_INT_LITERAL) {
        /* Parse integer value from token text */
        char *endptr;
        long value = strtol(token->text, &endptr, 0);
        source_location_t loc = token->location;
        parser_advance(parser);
        return ast_create_int_literal(value, token->text, token->length, loc);
    }
    
    /* Character literal */
    if (token->type == TOKEN_CHAR_LITERAL) {
        /* For char literals, extract the character value from the token text */
        char value = '\0';
        if (token->length >= 3) {  /* 'x' is at least 3 chars with quotes */
            value = token->text[1];  /* Character is between quotes */
        }
        source_location_t loc = token->location;
        parser_advance(parser);
        return ast_create_char_literal(value, token->text, token->length, loc);
    }
    
    /* String literal */
    if (token->type == TOKEN_STRING_LITERAL) {
        /* String value is in token->text (with quotes), store the raw string */
        source_location_t loc = token->location;
        /* For Phase 5, store raw string; Phase 7+ will decode it */
        parser_advance(parser);
        return ast_create_string_literal(token->text, token->length, token->text, token->length, loc);
    }
    
    /* Identifier */
    if (token->type == TOKEN_IDENTIFIER) {
        const char *name = token->text;
        size_t len = token->length;
        source_location_t loc = token->location;
        parser_advance(parser);
        return ast_create_identifier(name, len, loc);
    }
    
    /* Parenthesized expression */
    if (token->type == TOKEN_LPAREN) {
        parser_advance(parser);
        
        ast_node_t *expr = parser_parse_expression(parser);
        if (expr == NULL) {
            parser_error(parser, "Expected expression in parentheses");
            return NULL;
        }
        
        if (!parser_match(parser, TOKEN_RPAREN)) {
            parser_error(parser, "Expected ) after expression");
            ast_destroy(expr);
            return NULL;
        }
        
        return expr;
    }
    
    /* Cast expression: (type) expr - simplified for Phase 5
     * Only handle simple type casts like (int), (char), etc.
     * Full type parsing deferred to Phase 7+ */
    if (token->type == TOKEN_LPAREN) {
        token_t *next = parser_peek_ahead(parser, 1);
        if (next != NULL && (next->type == TOKEN_KW_INT || next->type == TOKEN_KW_CHAR ||
                             next->type == TOKEN_KW_VOID)) {
            /* This looks like a cast - parse it */
            parser_advance(parser);  /* Skip ( */
            
            type_specifier_t target_type = TYPE_INT;  /* Default */
            if (next->type == TOKEN_KW_INT) {
                target_type = TYPE_INT;
            } else if (next->type == TOKEN_KW_CHAR) {
                target_type = TYPE_CHAR;
            } else if (next->type == TOKEN_KW_VOID) {
                target_type = TYPE_VOID;
            }
            
            parser_advance(parser);  /* Skip type keyword */
            
            if (!parser_match(parser, TOKEN_RPAREN)) {
                parser_error(parser, "Expected ) after cast type");
                return NULL;
            }
            
            ast_node_t *operand = parser_parse_unary(parser);
            if (operand == NULL) {
                parser_error(parser, "Expected expression after cast");
                return NULL;
            }
            
            return ast_create_cast_expr(target_type, 0, operand, token->location);
        }
    }
    
    /* Error: unexpected token */
    parser_error(parser, "Unexpected token in expression");
    return NULL;
}
