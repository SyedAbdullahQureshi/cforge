#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/cforge.h"

/* ===== AST Node Creation ===== */

/* Generic node allocator */
static ast_node_t *ast_alloc(ast_node_kind_t kind)
{
    ast_node_t *node = (ast_node_t *)malloc(sizeof(ast_node_t));
    if (node == NULL) {
        return NULL;
    }
    memset(node, 0, sizeof(ast_node_t));
    node->kind = kind;
    return node;
}

/* Create translation unit (root) */
ast_node_t *ast_create_translation_unit(void)
{
    return ast_alloc(AST_TRANSLATION_UNIT);
}

/* Create function declaration */
ast_node_t *ast_create_function_decl(const char *name, size_t name_len,
                                      type_specifier_t return_type,
                                      source_location_t location)
{
    ast_node_t *node = ast_alloc(AST_FUNCTION_DECL);
    if (node == NULL) {
        return NULL;
    }
    
    node->data.function_decl.return_type = return_type;
    node->data.function_decl.declarator.name = name;
    node->data.function_decl.declarator.name_length = name_len;
    node->data.function_decl.declarator.location = location;
    node->data.function_decl.declarator.pointer_level = 0;
    node->data.function_decl.declarator.array_size = 0;
    node->data.function_decl.body = NULL;
    node->data.function_decl.parameters.params = NULL;
    node->data.function_decl.parameters.num_params = 0;
    
    return node;
}

/* Create variable declaration */
ast_node_t *ast_create_var_decl(const char *name, size_t name_len,
                                 type_specifier_t type,
                                 source_location_t location)
{
    ast_node_t *node = ast_alloc(AST_VAR_DECL);
    if (node == NULL) {
        return NULL;
    }
    
    node->data.var_decl.type = type;
    node->data.var_decl.declarator.name = name;
    node->data.var_decl.declarator.name_length = name_len;
    node->data.var_decl.declarator.location = location;
    node->data.var_decl.declarator.pointer_level = 0;
    node->data.var_decl.declarator.array_size = 0;
    node->data.var_decl.initializer = NULL;
    
    return node;
}

/* Create compound statement */
ast_node_t *ast_create_compound_stmt(void)
{
    return ast_alloc(AST_COMPOUND_STMT);
}

/* Create expression statement */
ast_node_t *ast_create_expr_stmt(ast_node_t *expr)
{
    ast_node_t *node = ast_alloc(AST_EXPR_STMT);
    if (node == NULL) {
        return NULL;
    }
    node->data.expr_stmt.expression = expr;
    return node;
}

/* Create return statement */
ast_node_t *ast_create_return_stmt(ast_node_t *value, source_location_t location)
{
    ast_node_t *node = ast_alloc(AST_RETURN_STMT);
    if (node == NULL) {
        return NULL;
    }
    node->data.return_stmt.value = value;
    node->data.return_stmt.location = location;
    return node;
}

/* Create if statement */
ast_node_t *ast_create_if_stmt(ast_node_t *condition, ast_node_t *then_stmt,
                                ast_node_t *else_stmt)
{
    ast_node_t *node = ast_alloc(AST_IF_STMT);
    if (node == NULL) {
        return NULL;
    }
    node->data.if_stmt.condition = condition;
    node->data.if_stmt.then_stmt = then_stmt;
    node->data.if_stmt.else_stmt = else_stmt;
    return node;
}

/* Create while statement */
ast_node_t *ast_create_while_stmt(ast_node_t *condition, ast_node_t *body)
{
    ast_node_t *node = ast_alloc(AST_WHILE_STMT);
    if (node == NULL) {
        return NULL;
    }
    node->data.while_stmt.condition = condition;
    node->data.while_stmt.body = body;
    return node;
}

/* Create for statement */
ast_node_t *ast_create_for_stmt(ast_node_t *init, ast_node_t *condition,
                                 ast_node_t *update, ast_node_t *body)
{
    ast_node_t *node = ast_alloc(AST_FOR_STMT);
    if (node == NULL) {
        return NULL;
    }
    node->data.for_stmt.init = init;
    node->data.for_stmt.condition = condition;
    node->data.for_stmt.update = update;
    node->data.for_stmt.body = body;
    return node;
}

/* Create break statement */
ast_node_t *ast_create_break_stmt(source_location_t location)
{
    ast_node_t *node = ast_alloc(AST_BREAK_STMT);
    if (node == NULL) {
        return NULL;
    }
    node->data.break_stmt.location = location;
    return node;
}

/* Create continue statement */
ast_node_t *ast_create_continue_stmt(source_location_t location)
{
    ast_node_t *node = ast_alloc(AST_CONTINUE_STMT);
    if (node == NULL) {
        return NULL;
    }
    node->data.continue_stmt.location = location;
    return node;
}

/* Create binary expression */
ast_node_t *ast_create_binary_expr(ast_node_t *left, ast_node_t *right,
                                    token_type_t operator, source_location_t op_loc)
{
    ast_node_t *node = ast_alloc(AST_BINARY_EXPR);
    if (node == NULL) {
        return NULL;
    }
    node->data.binary_expr.left = left;
    node->data.binary_expr.right = right;
    node->data.binary_expr.operator = operator;
    node->data.binary_expr.op_location = op_loc;
    return node;
}

/* Create unary expression */
ast_node_t *ast_create_unary_expr(ast_node_t *operand, token_type_t operator,
                                   int is_postfix, source_location_t op_loc)
{
    ast_node_t *node = ast_alloc(AST_UNARY_EXPR);
    if (node == NULL) {
        return NULL;
    }
    node->data.unary_expr.operand = operand;
    node->data.unary_expr.operator = operator;
    node->data.unary_expr.is_postfix = is_postfix;
    node->data.unary_expr.op_location = op_loc;
    return node;
}

/* Create function call */
ast_node_t *ast_create_call_expr(ast_node_t *function, source_location_t paren_loc)
{
    ast_node_t *node = ast_alloc(AST_CALL_EXPR);
    if (node == NULL) {
        return NULL;
    }
    node->data.call_expr.function = function;
    node->data.call_expr.paren_location = paren_loc;
    node->data.call_expr.arguments = NULL;
    node->data.call_expr.num_arguments = 0;
    return node;
}

/* Create subscript expression */
ast_node_t *ast_create_subscript_expr(ast_node_t *array, ast_node_t *index,
                                       source_location_t bracket_loc)
{
    ast_node_t *node = ast_alloc(AST_SUBSCRIPT_EXPR);
    if (node == NULL) {
        return NULL;
    }
    node->data.subscript_expr.array = array;
    node->data.subscript_expr.index = index;
    node->data.subscript_expr.bracket_location = bracket_loc;
    return node;
}

/* Create member access */
ast_node_t *ast_create_member_expr(ast_node_t *object, const char *member_name,
                                    size_t member_name_len, int is_arrow,
                                    source_location_t location)
{
    ast_node_t *node = ast_alloc(AST_MEMBER_EXPR);
    if (node == NULL) {
        return NULL;
    }
    node->data.member_expr.object = object;
    node->data.member_expr.member_name = member_name;
    node->data.member_expr.member_name_length = member_name_len;
    node->data.member_expr.is_arrow = is_arrow;
    node->data.member_expr.location = location;
    return node;
}

/* Create cast expression */
ast_node_t *ast_create_cast_expr(type_specifier_t target_type, int pointer_level,
                                  ast_node_t *operand, source_location_t location)
{
    ast_node_t *node = ast_alloc(AST_CAST_EXPR);
    if (node == NULL) {
        return NULL;
    }
    node->data.cast_expr.target_type = target_type;
    node->data.cast_expr.target_pointer_level = pointer_level;
    node->data.cast_expr.operand = operand;
    node->data.cast_expr.location = location;
    return node;
}

/* Create identifier */
ast_node_t *ast_create_identifier(const char *name, size_t name_len,
                                   source_location_t location)
{
    ast_node_t *node = ast_alloc(AST_IDENTIFIER);
    if (node == NULL) {
        return NULL;
    }
    node->data.identifier.name = name;
    node->data.identifier.name_length = name_len;
    node->data.identifier.location = location;
    return node;
}

/* Create integer literal */
ast_node_t *ast_create_int_literal(long value, const char *raw_text,
                                    size_t raw_text_len, source_location_t location)
{
    ast_node_t *node = ast_alloc(AST_INT_LITERAL);
    if (node == NULL) {
        return NULL;
    }
    node->data.int_literal.value = value;
    node->data.int_literal.raw_text = raw_text;
    node->data.int_literal.raw_text_length = raw_text_len;
    node->data.int_literal.location = location;
    return node;
}

/* Create character literal */
ast_node_t *ast_create_char_literal(char value, const char *raw_text,
                                     size_t raw_text_len, source_location_t location)
{
    ast_node_t *node = ast_alloc(AST_CHAR_LITERAL);
    if (node == NULL) {
        return NULL;
    }
    node->data.char_literal.value = value;
    node->data.char_literal.raw_text = raw_text;
    node->data.char_literal.raw_text_length = raw_text_len;
    node->data.char_literal.location = location;
    return node;
}

/* Create string literal */
ast_node_t *ast_create_string_literal(const char *value, size_t length,
                                       const char *raw_text, size_t raw_text_len,
                                       source_location_t location)
{
    ast_node_t *node = ast_alloc(AST_STRING_LITERAL);
    if (node == NULL) {
        return NULL;
    }
    node->data.string_literal.value = value;
    node->data.string_literal.length = length;
    node->data.string_literal.raw_text = raw_text;
    node->data.string_literal.raw_text_length = raw_text_len;
    node->data.string_literal.location = location;
    return node;
}

/* ===== AST Mutation Helpers ===== */

/* Add statement to compound statement */
void ast_add_statement(ast_node_t *compound_stmt, ast_node_t *stmt)
{
    if (compound_stmt == NULL || compound_stmt->kind != AST_COMPOUND_STMT || stmt == NULL) {
        return;
    }
    
    ast_compound_stmt_t *cs = &compound_stmt->data.compound_stmt;
    
    /* Allocate more space if needed */
    size_t new_capacity = (cs->num_statements == 0) ? 10 : cs->num_statements * 2;
    if (cs->num_statements % 10 == 0 && cs->num_statements > 0) {
        new_capacity = cs->num_statements + 10;
    }
    
    if (cs->num_statements == 0 || cs->num_statements % 10 == 0) {
        ast_node_t **new_stmts = (ast_node_t **)realloc(cs->statements,
                                                         new_capacity * sizeof(ast_node_t *));
        if (new_stmts != NULL) {
            cs->statements = new_stmts;
        }
    }
    
    if (cs->statements != NULL) {
        cs->statements[cs->num_statements++] = stmt;
    }
}

/* Add declaration to translation unit */
void ast_add_declaration(ast_node_t *translation_unit, ast_node_t *decl)
{
    if (translation_unit == NULL || translation_unit->kind != AST_TRANSLATION_UNIT || decl == NULL) {
        return;
    }
    
    ast_translation_unit_t *tu = &translation_unit->data.translation_unit;
    
    /* Allocate more space if needed */
    if (tu->num_declarations % 10 == 0) {
        size_t new_capacity = (tu->num_declarations == 0) ? 10 : tu->num_declarations + 10;
        ast_node_t **new_decls = (ast_node_t **)realloc(tu->declarations,
                                                         new_capacity * sizeof(ast_node_t *));
        if (new_decls != NULL) {
            tu->declarations = new_decls;
        }
    }
    
    if (tu->declarations != NULL) {
        tu->declarations[tu->num_declarations++] = decl;
    }
}

/* Add argument to function call */
void ast_add_argument(ast_node_t *call_expr, ast_node_t *arg)
{
    if (call_expr == NULL || call_expr->kind != AST_CALL_EXPR || arg == NULL) {
        return;
    }
    
    ast_call_expr_t *ce = &call_expr->data.call_expr;
    
    /* Allocate more space if needed */
    if (ce->num_arguments % 10 == 0) {
        size_t new_capacity = (ce->num_arguments == 0) ? 10 : ce->num_arguments + 10;
        ast_node_t **new_args = (ast_node_t **)realloc(ce->arguments,
                                                        new_capacity * sizeof(ast_node_t *));
        if (new_args != NULL) {
            ce->arguments = new_args;
        }
    }
    
    if (ce->arguments != NULL) {
        ce->arguments[ce->num_arguments++] = arg;
    }
}

/* Add parameter to function */
void ast_add_parameter(ast_node_t *func_decl, const char *param_name,
                       size_t param_name_len, type_specifier_t param_type)
{
    if (func_decl == NULL || func_decl->kind != AST_FUNCTION_DECL) {
        return;
    }
    
    (void)param_type;  /* Parameter type stored in declarator for Phase 5+ */
    
    ast_function_decl_t *fd = &func_decl->data.function_decl;
    
    /* Allocate more space if needed */
    if (fd->parameters.num_params % 10 == 0) {
        size_t new_capacity = (fd->parameters.num_params == 0) ? 10 : fd->parameters.num_params + 10;
        declarator_t *new_params = (declarator_t *)realloc(fd->parameters.params,
                                                            new_capacity * sizeof(declarator_t));
        if (new_params != NULL) {
            fd->parameters.params = new_params;
        }
    }
    
    if (fd->parameters.params != NULL) {
        declarator_t *param = &fd->parameters.params[fd->parameters.num_params++];
        param->name = param_name;
        param->name_length = param_name_len;
        param->pointer_level = 0;
        param->array_size = 0;
    }
}

/* Set initializer for variable */
void ast_set_initializer(ast_node_t *var_decl, ast_node_t *initializer)
{
    if (var_decl == NULL || var_decl->kind != AST_VAR_DECL) {
        return;
    }
    var_decl->data.var_decl.initializer = initializer;
}

/* Set body for function */
void ast_set_function_body(ast_node_t *func_decl, ast_node_t *body)
{
    if (func_decl == NULL || func_decl->kind != AST_FUNCTION_DECL) {
        return;
    }
    func_decl->data.function_decl.body = body;
}

/* ===== AST Destruction ===== */

/* Recursively destroy AST node and children */
void ast_destroy(ast_node_t *node)
{
    if (node == NULL) {
        return;
    }
    
    switch (node->kind) {
        case AST_TRANSLATION_UNIT: {
            ast_translation_unit_t *tu = &node->data.translation_unit;
            for (size_t i = 0; i < tu->num_declarations; i++) {
                ast_destroy(tu->declarations[i]);
            }
            free(tu->declarations);
            break;
        }
        
        case AST_FUNCTION_DECL: {
            ast_function_decl_t *fd = &node->data.function_decl;
            ast_destroy(fd->body);
            free(fd->parameters.params);
            break;
        }
        
        case AST_VAR_DECL: {
            ast_var_decl_t *vd = &node->data.var_decl;
            ast_destroy(vd->initializer);
            break;
        }
        
        case AST_COMPOUND_STMT: {
            ast_compound_stmt_t *cs = &node->data.compound_stmt;
            for (size_t i = 0; i < cs->num_statements; i++) {
                ast_destroy(cs->statements[i]);
            }
            free(cs->statements);
            break;
        }
        
        case AST_EXPR_STMT: {
            ast_expr_stmt_t *es = &node->data.expr_stmt;
            ast_destroy(es->expression);
            break;
        }
        
        case AST_RETURN_STMT: {
            ast_return_stmt_t *rs = &node->data.return_stmt;
            ast_destroy(rs->value);
            break;
        }
        
        case AST_IF_STMT: {
            ast_if_stmt_t *is = &node->data.if_stmt;
            ast_destroy(is->condition);
            ast_destroy(is->then_stmt);
            ast_destroy(is->else_stmt);
            break;
        }
        
        case AST_WHILE_STMT: {
            ast_while_stmt_t *ws = &node->data.while_stmt;
            ast_destroy(ws->condition);
            ast_destroy(ws->body);
            break;
        }
        
        case AST_FOR_STMT: {
            ast_for_stmt_t *fs = &node->data.for_stmt;
            ast_destroy(fs->init);
            ast_destroy(fs->condition);
            ast_destroy(fs->update);
            ast_destroy(fs->body);
            break;
        }
        
        case AST_BINARY_EXPR: {
            ast_binary_expr_t *be = &node->data.binary_expr;
            ast_destroy(be->left);
            ast_destroy(be->right);
            break;
        }
        
        case AST_UNARY_EXPR: {
            ast_unary_expr_t *ue = &node->data.unary_expr;
            ast_destroy(ue->operand);
            break;
        }
        
        case AST_CALL_EXPR: {
            ast_call_expr_t *ce = &node->data.call_expr;
            ast_destroy(ce->function);
            for (size_t i = 0; i < ce->num_arguments; i++) {
                ast_destroy(ce->arguments[i]);
            }
            free(ce->arguments);
            break;
        }
        
        case AST_SUBSCRIPT_EXPR: {
            ast_subscript_expr_t *se = &node->data.subscript_expr;
            ast_destroy(se->array);
            ast_destroy(se->index);
            break;
        }
        
        case AST_MEMBER_EXPR: {
            ast_member_expr_t *me = &node->data.member_expr;
            ast_destroy(me->object);
            break;
        }
        
        case AST_CAST_EXPR: {
            ast_cast_expr_t *ce = &node->data.cast_expr;
            ast_destroy(ce->operand);
            break;
        }
        
        default:
            /* Leaf nodes: IDENTIFIER, INT_LITERAL, CHAR_LITERAL, STRING_LITERAL */
            /* BREAK_STMT, CONTINUE_STMT */
            break;
    }
    
    free(node);
}

/* ===== AST Debugging/Printing ===== */

const char *ast_kind_to_string(ast_node_kind_t kind)
{
    switch (kind) {
        case AST_TRANSLATION_UNIT:    return "TranslationUnit";
        case AST_FUNCTION_DECL:       return "FunctionDecl";
        case AST_VAR_DECL:            return "VarDecl";
        case AST_COMPOUND_STMT:       return "CompoundStmt";
        case AST_EXPR_STMT:           return "ExprStmt";
        case AST_RETURN_STMT:         return "ReturnStmt";
        case AST_IF_STMT:             return "IfStmt";
        case AST_WHILE_STMT:          return "WhileStmt";
        case AST_FOR_STMT:            return "ForStmt";
        case AST_BREAK_STMT:          return "BreakStmt";
        case AST_CONTINUE_STMT:       return "ContinueStmt";
        case AST_BINARY_EXPR:         return "BinaryExpr";
        case AST_UNARY_EXPR:          return "UnaryExpr";
        case AST_CALL_EXPR:           return "CallExpr";
        case AST_SUBSCRIPT_EXPR:      return "SubscriptExpr";
        case AST_MEMBER_EXPR:         return "MemberExpr";
        case AST_CAST_EXPR:           return "CastExpr";
        case AST_IDENTIFIER:          return "Identifier";
        case AST_INT_LITERAL:         return "IntLiteral";
        case AST_CHAR_LITERAL:        return "CharLiteral";
        case AST_STRING_LITERAL:      return "StringLiteral";
        default:                      return "Unknown";
    }
}

static const char *type_specifier_to_string(type_specifier_t type)
{
    switch (type) {
        case TYPE_VOID:   return "void";
        case TYPE_INT:    return "int";
        case TYPE_CHAR:   return "char";
        case TYPE_STRUCT: return "struct";
        case TYPE_UNION:  return "union";
        case TYPE_ENUM:   return "enum";
        default:          return "unknown";
    }
}

/* Print AST node (simple one-line format) */
void ast_print(const ast_node_t *node)
{
    if (node == NULL) {
        printf("(null)\n");
        return;
    }
    
    printf("%s", ast_kind_to_string(node->kind));
    
    switch (node->kind) {
        case AST_IDENTIFIER:
            printf("(%.*s)", (int)node->data.identifier.name_length,
                   node->data.identifier.name);
            break;
        
        case AST_INT_LITERAL:
            printf("(%ld)", node->data.int_literal.value);
            break;
        
        case AST_CHAR_LITERAL:
            printf("('%c')", node->data.char_literal.value);
            break;
        
        case AST_FUNCTION_DECL:
            printf("(%.*s : %s)",
                   (int)node->data.function_decl.declarator.name_length,
                   node->data.function_decl.declarator.name,
                   type_specifier_to_string(node->data.function_decl.return_type));
            break;
        
        case AST_VAR_DECL:
            printf("(%.*s : %s)",
                   (int)node->data.var_decl.declarator.name_length,
                   node->data.var_decl.declarator.name,
                   type_specifier_to_string(node->data.var_decl.type));
            break;
        
        default:
            break;
    }
    
    printf("\n");
}

/* Print AST with debug information (hierarchical) */
static void ast_print_debug_recursive(const ast_node_t *node, int depth)
{
    if (node == NULL) {
        return;
    }
    
    for (int i = 0; i < depth; i++) {
        printf("  ");
    }
    
    printf("├─ %s", ast_kind_to_string(node->kind));
    
    switch (node->kind) {
        case AST_IDENTIFIER:
            printf(" [%.*s] @ line %zu col %zu",
                   (int)node->data.identifier.name_length,
                   node->data.identifier.name,
                   node->data.identifier.location.line,
                   node->data.identifier.location.column);
            break;
        
        case AST_INT_LITERAL:
            printf(" [%ld] @ line %zu col %zu",
                   node->data.int_literal.value,
                   node->data.int_literal.location.line,
                   node->data.int_literal.location.column);
            break;
        
        case AST_CHAR_LITERAL:
            printf(" ['%c'] @ line %zu col %zu",
                   node->data.char_literal.value,
                   node->data.char_literal.location.line,
                   node->data.char_literal.location.column);
            break;
        
        case AST_STRING_LITERAL:
            printf(" [\"%.*s\"] @ line %zu col %zu",
                   (int)(node->data.string_literal.length > 20 ? 20 : node->data.string_literal.length),
                   node->data.string_literal.value,
                   node->data.string_literal.location.line,
                   node->data.string_literal.location.column);
            break;
        
        case AST_FUNCTION_DECL:
            printf(" [%.*s : %s]",
                   (int)node->data.function_decl.declarator.name_length,
                   node->data.function_decl.declarator.name,
                   type_specifier_to_string(node->data.function_decl.return_type));
            break;
        
        case AST_VAR_DECL:
            printf(" [%.*s : %s]",
                   (int)node->data.var_decl.declarator.name_length,
                   node->data.var_decl.declarator.name,
                   type_specifier_to_string(node->data.var_decl.type));
            break;
        
        case AST_BINARY_EXPR:
            printf(" [op: %s]", token_type_to_string(node->data.binary_expr.operator));
            break;
        
        case AST_UNARY_EXPR:
            printf(" [op: %s %s]",
                   token_type_to_string(node->data.unary_expr.operator),
                   node->data.unary_expr.is_postfix ? "(postfix)" : "(prefix)");
            break;
        
        default:
            break;
    }
    
    printf("\n");
    
    /* Recursively print children based on node type */
    switch (node->kind) {
        case AST_TRANSLATION_UNIT: {
            const ast_translation_unit_t *tu = &node->data.translation_unit;
            for (size_t i = 0; i < tu->num_declarations; i++) {
                ast_print_debug_recursive(tu->declarations[i], depth + 1);
            }
            break;
        }
        
        case AST_FUNCTION_DECL: {
            const ast_function_decl_t *fd = &node->data.function_decl;
            if (fd->parameters.num_params > 0) {
                for (int i = 0; i < depth + 1; i++) printf("  ");
                printf("├─ Parameters (%zu):\n", fd->parameters.num_params);
                for (size_t i = 0; i < fd->parameters.num_params; i++) {
                    for (int j = 0; j < depth + 2; j++) printf("  ");
                    printf("- %.*s\n", (int)fd->parameters.params[i].name_length,
                           fd->parameters.params[i].name);
                }
            }
            if (fd->body != NULL) {
                ast_print_debug_recursive(fd->body, depth + 1);
            }
            break;
        }
        
        case AST_VAR_DECL: {
            const ast_var_decl_t *vd = &node->data.var_decl;
            if (vd->initializer != NULL) {
                ast_print_debug_recursive(vd->initializer, depth + 1);
            }
            break;
        }
        
        case AST_COMPOUND_STMT: {
            const ast_compound_stmt_t *cs = &node->data.compound_stmt;
            for (size_t i = 0; i < cs->num_statements; i++) {
                ast_print_debug_recursive(cs->statements[i], depth + 1);
            }
            break;
        }
        
        case AST_EXPR_STMT: {
            const ast_expr_stmt_t *es = &node->data.expr_stmt;
            ast_print_debug_recursive(es->expression, depth + 1);
            break;
        }
        
        case AST_RETURN_STMT: {
            const ast_return_stmt_t *rs = &node->data.return_stmt;
            if (rs->value != NULL) {
                ast_print_debug_recursive(rs->value, depth + 1);
            }
            break;
        }
        
        case AST_IF_STMT: {
            const ast_if_stmt_t *is = &node->data.if_stmt;
            for (int i = 0; i < depth + 1; i++) printf("  ");
            printf("├─ Condition:\n");
            ast_print_debug_recursive(is->condition, depth + 2);
            for (int i = 0; i < depth + 1; i++) printf("  ");
            printf("├─ Then:\n");
            ast_print_debug_recursive(is->then_stmt, depth + 2);
            if (is->else_stmt != NULL) {
                for (int i = 0; i < depth + 1; i++) printf("  ");
                printf("├─ Else:\n");
                ast_print_debug_recursive(is->else_stmt, depth + 2);
            }
            break;
        }
        
        case AST_WHILE_STMT: {
            const ast_while_stmt_t *ws = &node->data.while_stmt;
            for (int i = 0; i < depth + 1; i++) printf("  ");
            printf("├─ Condition:\n");
            ast_print_debug_recursive(ws->condition, depth + 2);
            for (int i = 0; i < depth + 1; i++) printf("  ");
            printf("├─ Body:\n");
            ast_print_debug_recursive(ws->body, depth + 2);
            break;
        }
        
        case AST_FOR_STMT: {
            const ast_for_stmt_t *fs = &node->data.for_stmt;
            if (fs->init != NULL) {
                for (int i = 0; i < depth + 1; i++) printf("  ");
                printf("├─ Init:\n");
                ast_print_debug_recursive(fs->init, depth + 2);
            }
            if (fs->condition != NULL) {
                for (int i = 0; i < depth + 1; i++) printf("  ");
                printf("├─ Condition:\n");
                ast_print_debug_recursive(fs->condition, depth + 2);
            }
            if (fs->update != NULL) {
                for (int i = 0; i < depth + 1; i++) printf("  ");
                printf("├─ Update:\n");
                ast_print_debug_recursive(fs->update, depth + 2);
            }
            for (int i = 0; i < depth + 1; i++) printf("  ");
            printf("├─ Body:\n");
            ast_print_debug_recursive(fs->body, depth + 2);
            break;
        }
        
        case AST_BINARY_EXPR: {
            const ast_binary_expr_t *be = &node->data.binary_expr;
            for (int i = 0; i < depth + 1; i++) printf("  ");
            printf("├─ Left:\n");
            ast_print_debug_recursive(be->left, depth + 2);
            for (int i = 0; i < depth + 1; i++) printf("  ");
            printf("├─ Right:\n");
            ast_print_debug_recursive(be->right, depth + 2);
            break;
        }
        
        case AST_UNARY_EXPR: {
            const ast_unary_expr_t *ue = &node->data.unary_expr;
            ast_print_debug_recursive(ue->operand, depth + 1);
            break;
        }
        
        case AST_CALL_EXPR: {
            const ast_call_expr_t *ce = &node->data.call_expr;
            for (int i = 0; i < depth + 1; i++) printf("  ");
            printf("├─ Function:\n");
            ast_print_debug_recursive(ce->function, depth + 2);
            if (ce->num_arguments > 0) {
                for (int i = 0; i < depth + 1; i++) printf("  ");
                printf("├─ Arguments (%zu):\n", ce->num_arguments);
                for (size_t i = 0; i < ce->num_arguments; i++) {
                    ast_print_debug_recursive(ce->arguments[i], depth + 2);
                }
            }
            break;
        }
        
        case AST_SUBSCRIPT_EXPR: {
            const ast_subscript_expr_t *se = &node->data.subscript_expr;
            for (int i = 0; i < depth + 1; i++) printf("  ");
            printf("├─ Array:\n");
            ast_print_debug_recursive(se->array, depth + 2);
            for (int i = 0; i < depth + 1; i++) printf("  ");
            printf("├─ Index:\n");
            ast_print_debug_recursive(se->index, depth + 2);
            break;
        }
        
        case AST_MEMBER_EXPR: {
            const ast_member_expr_t *me = &node->data.member_expr;
            ast_print_debug_recursive(me->object, depth + 1);
            break;
        }
        
        case AST_CAST_EXPR: {
            const ast_cast_expr_t *ce = &node->data.cast_expr;
            ast_print_debug_recursive(ce->operand, depth + 1);
            break;
        }
        
        default:
            break;
    }
}

void ast_print_debug(const ast_node_t *node)
{
    printf("\n===== AST =====\n");
    ast_print_debug_recursive(node, 0);
    printf("\n");
}
