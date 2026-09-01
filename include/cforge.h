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

/* ===== Phase 4: AST Foundation + Parser Infrastructure ===== */

/* Forward declarations */
typedef struct ast_node ast_node_t;

/* AST node type discriminator */
typedef enum {
    AST_TRANSLATION_UNIT = 0,
    AST_FUNCTION_DECL,
    AST_VAR_DECL,
    AST_COMPOUND_STMT,
    AST_EXPR_STMT,
    AST_RETURN_STMT,
    AST_IF_STMT,
    AST_WHILE_STMT,
    AST_FOR_STMT,
    AST_BREAK_STMT,
    AST_CONTINUE_STMT,
    AST_BINARY_EXPR,
    AST_UNARY_EXPR,
    AST_CALL_EXPR,
    AST_SUBSCRIPT_EXPR,
    AST_MEMBER_EXPR,
    AST_CAST_EXPR,
    AST_IDENTIFIER,
    AST_INT_LITERAL,
    AST_CHAR_LITERAL,
    AST_STRING_LITERAL,
} ast_node_kind_t;

/* Type specifier for declarations */
typedef enum {
    TYPE_VOID,
    TYPE_INT,
    TYPE_CHAR,
    TYPE_STRUCT,
    TYPE_UNION,
    TYPE_ENUM,
} type_specifier_t;

/* Declarator information (name, pointer level, array dimensions) */
typedef struct {
    const char *name;
    size_t name_length;
    int pointer_level;     /* 0 = not a pointer, 1 = *, 2 = **, etc. */
    int array_size;        /* 0 = not an array, >0 = array dimension */
    source_location_t location;
} declarator_t;

/* Translation unit (root of AST) */
typedef struct {
    ast_node_t **declarations;
    size_t num_declarations;
} ast_translation_unit_t;

/* Function declaration */
typedef struct {
    declarator_t declarator;
    type_specifier_t return_type;
    ast_node_t *body;                /* Compound statement or NULL for forward decl */
    struct {
        declarator_t *params;
        size_t num_params;
    } parameters;
} ast_function_decl_t;

/* Variable declaration */
typedef struct {
    declarator_t declarator;
    type_specifier_t type;
    ast_node_t *initializer;         /* NULL if no initializer */
} ast_var_decl_t;

/* Compound statement { ... } */
typedef struct {
    ast_node_t **statements;
    size_t num_statements;
} ast_compound_stmt_t;

/* Expression statement expr; */
typedef struct {
    ast_node_t *expression;
} ast_expr_stmt_t;

/* Return statement */
typedef struct {
    ast_node_t *value;               /* NULL for bare return */
    source_location_t location;
} ast_return_stmt_t;

/* If statement */
typedef struct {
    ast_node_t *condition;
    ast_node_t *then_stmt;
    ast_node_t *else_stmt;           /* NULL if no else */
} ast_if_stmt_t;

/* While loop */
typedef struct {
    ast_node_t *condition;
    ast_node_t *body;
} ast_while_stmt_t;

/* For loop */
typedef struct {
    ast_node_t *init;                /* NULL if not present */
    ast_node_t *condition;           /* NULL if not present */
    ast_node_t *update;              /* NULL if not present */
    ast_node_t *body;
} ast_for_stmt_t;

/* Break statement */
typedef struct {
    source_location_t location;
} ast_break_stmt_t;

/* Continue statement */
typedef struct {
    source_location_t location;
} ast_continue_stmt_t;

/* Binary expression: left op right */
typedef struct {
    ast_node_t *left;
    ast_node_t *right;
    token_type_t operator;           /* e.g., TOKEN_PLUS, TOKEN_EQ, etc. */
    source_location_t op_location;
} ast_binary_expr_t;

/* Unary expression: op operand */
typedef struct {
    ast_node_t *operand;
    token_type_t operator;           /* e.g., TOKEN_MINUS, TOKEN_LOGICAL_NOT, etc. */
    int is_postfix;                  /* 0=prefix, 1=postfix (++, --) */
    source_location_t op_location;
} ast_unary_expr_t;

/* Function call: func(arg1, arg2, ...) */
typedef struct {
    ast_node_t *function;
    ast_node_t **arguments;
    size_t num_arguments;
    source_location_t paren_location;
} ast_call_expr_t;

/* Array subscript: expr[index] */
typedef struct {
    ast_node_t *array;
    ast_node_t *index;
    source_location_t bracket_location;
} ast_subscript_expr_t;

/* Member access: expr.field or expr->field */
typedef struct {
    ast_node_t *object;
    const char *member_name;
    size_t member_name_length;
    int is_arrow;                    /* 0=dot, 1=arrow */
    source_location_t location;
} ast_member_expr_t;

/* Cast expression: (type) expr */
typedef struct {
    type_specifier_t target_type;
    int target_pointer_level;
    ast_node_t *operand;
    source_location_t location;
} ast_cast_expr_t;

/* Identifier */
typedef struct {
    const char *name;
    size_t name_length;
    source_location_t location;
} ast_identifier_t;

/* Integer literal */
typedef struct {
    long value;
    const char *raw_text;            /* Original text for debugging */
    size_t raw_text_length;
    source_location_t location;
} ast_int_literal_t;

/* Character literal */
typedef struct {
    char value;
    const char *raw_text;            /* Original text with quotes */
    size_t raw_text_length;
    source_location_t location;
} ast_char_literal_t;

/* String literal */
typedef struct {
    const char *value;               /* Decoded string */
    size_t length;
    const char *raw_text;            /* Original text with quotes */
    size_t raw_text_length;
    source_location_t location;
} ast_string_literal_t;

/* Main AST node structure (union-based) */
struct ast_node {
    ast_node_kind_t kind;
    union {
        ast_translation_unit_t translation_unit;
        ast_function_decl_t function_decl;
        ast_var_decl_t var_decl;
        ast_compound_stmt_t compound_stmt;
        ast_expr_stmt_t expr_stmt;
        ast_return_stmt_t return_stmt;
        ast_if_stmt_t if_stmt;
        ast_while_stmt_t while_stmt;
        ast_for_stmt_t for_stmt;
        ast_break_stmt_t break_stmt;
        ast_continue_stmt_t continue_stmt;
        ast_binary_expr_t binary_expr;
        ast_unary_expr_t unary_expr;
        ast_call_expr_t call_expr;
        ast_subscript_expr_t subscript_expr;
        ast_member_expr_t member_expr;
        ast_cast_expr_t cast_expr;
        ast_identifier_t identifier;
        ast_int_literal_t int_literal;
        ast_char_literal_t char_literal;
        ast_string_literal_t string_literal;
    } data;
};

/* AST node creation functions */
ast_node_t *ast_create_translation_unit(void);
ast_node_t *ast_create_function_decl(const char *name, size_t name_len,
                                      type_specifier_t return_type,
                                      source_location_t location);
ast_node_t *ast_create_var_decl(const char *name, size_t name_len,
                                 type_specifier_t type,
                                 source_location_t location);
ast_node_t *ast_create_compound_stmt(void);
ast_node_t *ast_create_expr_stmt(ast_node_t *expr);
ast_node_t *ast_create_return_stmt(ast_node_t *value, source_location_t location);
ast_node_t *ast_create_if_stmt(ast_node_t *condition, ast_node_t *then_stmt,
                                ast_node_t *else_stmt);
ast_node_t *ast_create_while_stmt(ast_node_t *condition, ast_node_t *body);
ast_node_t *ast_create_for_stmt(ast_node_t *init, ast_node_t *condition,
                                 ast_node_t *update, ast_node_t *body);
ast_node_t *ast_create_break_stmt(source_location_t location);
ast_node_t *ast_create_continue_stmt(source_location_t location);
ast_node_t *ast_create_binary_expr(ast_node_t *left, ast_node_t *right,
                                    token_type_t operator, source_location_t op_loc);
ast_node_t *ast_create_unary_expr(ast_node_t *operand, token_type_t operator,
                                   int is_postfix, source_location_t op_loc);
ast_node_t *ast_create_call_expr(ast_node_t *function, source_location_t paren_loc);
ast_node_t *ast_create_subscript_expr(ast_node_t *array, ast_node_t *index,
                                       source_location_t bracket_loc);
ast_node_t *ast_create_member_expr(ast_node_t *object, const char *member_name,
                                    size_t member_name_len, int is_arrow,
                                    source_location_t location);
ast_node_t *ast_create_cast_expr(type_specifier_t target_type, int pointer_level,
                                  ast_node_t *operand, source_location_t location);
ast_node_t *ast_create_identifier(const char *name, size_t name_len,
                                   source_location_t location);
ast_node_t *ast_create_int_literal(long value, const char *raw_text,
                                    size_t raw_text_len, source_location_t location);
ast_node_t *ast_create_char_literal(char value, const char *raw_text,
                                     size_t raw_text_len, source_location_t location);
ast_node_t *ast_create_string_literal(const char *value, size_t length,
                                       const char *raw_text, size_t raw_text_len,
                                       source_location_t location);

/* AST mutation helpers */
void ast_add_statement(ast_node_t *compound_stmt, ast_node_t *stmt);
void ast_add_declaration(ast_node_t *translation_unit, ast_node_t *decl);
void ast_add_argument(ast_node_t *call_expr, ast_node_t *arg);
void ast_add_parameter(ast_node_t *func_decl, const char *param_name,
                       size_t param_name_len, type_specifier_t param_type);
void ast_set_initializer(ast_node_t *var_decl, ast_node_t *initializer);
void ast_set_function_body(ast_node_t *func_decl, ast_node_t *body);

/* AST destruction */
void ast_destroy(ast_node_t *node);

/* AST debugging/printing */
void ast_print(const ast_node_t *node);
void ast_print_debug(const ast_node_t *node);
const char *ast_kind_to_string(ast_node_kind_t kind);

/* ===== Parser Infrastructure ===== */

typedef struct {
    token_t **tokens;                /* Token stream */
    size_t num_tokens;
    size_t current_pos;              /* Current token position */
    const source_file_t *source;     /* Reference to source file */
    int had_error;                   /* Error flag */
    const char *error_message;       /* Last error message */
    source_location_t error_location;
} parser_t;

/* Parser creation and destruction */
parser_t *parser_create(const lexer_t *lexer, const source_file_t *source);
void parser_destroy(parser_t *parser);

/* Token stream operations */
token_t *parser_peek(const parser_t *parser);
token_t *parser_peek_ahead(const parser_t *parser, size_t n);
token_t *parser_advance(parser_t *parser);
int parser_match(parser_t *parser, token_type_t type);
int parser_check(const parser_t *parser, token_type_t type);
int parser_eof(const parser_t *parser);

/* Parser error handling */
void parser_error(parser_t *parser, const char *message);
void parser_error_at(parser_t *parser, source_location_t location,
                     const char *message);
int parser_had_error(const parser_t *parser);

/* ===== PHASE 5: Expression Parser ===== */

/* Expression parsing - recursive descent with operator precedence */
ast_node_t *parser_parse_expression(parser_t *parser);
ast_node_t *parser_parse_assignment(parser_t *parser);
ast_node_t *parser_parse_logical_or(parser_t *parser);
ast_node_t *parser_parse_logical_and(parser_t *parser);
ast_node_t *parser_parse_bitwise_or(parser_t *parser);
ast_node_t *parser_parse_bitwise_xor(parser_t *parser);
ast_node_t *parser_parse_bitwise_and(parser_t *parser);
ast_node_t *parser_parse_equality(parser_t *parser);
ast_node_t *parser_parse_relational(parser_t *parser);
ast_node_t *parser_parse_shift(parser_t *parser);
ast_node_t *parser_parse_additive(parser_t *parser);
ast_node_t *parser_parse_multiplicative(parser_t *parser);
ast_node_t *parser_parse_unary(parser_t *parser);
ast_node_t *parser_parse_postfix(parser_t *parser);
ast_node_t *parser_parse_primary(parser_t *parser);

#endif /* CFORGE_H */
