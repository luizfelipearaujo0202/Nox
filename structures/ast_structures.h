#pragma once

// structures/ast_structures.h

#include <stddef.h>
#include "structures.h"
#include "../var/var.h"
#include "../error/error_structures.h"

typedef enum {
NOX_AST_LITERAL,
NOX_AST_IDENTIFIER,
NOX_AST_BINARY,
NOX_AST_UNARY,

NOX_AST_ASSIGNMENT,

NOX_AST_BLOCK,
NOX_AST_IF,
NOX_AST_FOR,
NOX_AST_WHILE,

NOX_AST_BREAK,
NOX_AST_CONTINUE
} Nox_ASTNodeType;

typedef enum {
NOX_AST_OP_PLUS,
NOX_AST_OP_MINUS,
NOX_AST_OP_MULTIPLY,
NOX_AST_OP_DIVIDE,
NOX_AST_OP_MODULE,

NOX_AST_OP_EQUAL,        // ==
NOX_AST_OP_NOT_EQUAL,    // !=
NOX_AST_OP_LESS,         // <
NOX_AST_OP_GREATER,      // >
NOX_AST_OP_LESS_EQUAL,   // <=
NOX_AST_OP_GREATER_EQUAL,// >=

NOX_AST_OP_AND,
NOX_AST_OP_OR,
NOX_AST_OP_NOT
} Nox_ASTOperator;


  typedef 
struct NoxObject_AST_node {
  Nox_ASTNodeType type;

  union {
    NoxObject_token* token;

    // Unary
    struct {
      NoxObject_token* token;
      struct NoxObject_AST_node* operation;
      Nox_ASTOperator operand;
    } unary;

    // Binary
    struct {
      struct NoxObject_AST_node* left;
      Nox_ASTOperator op;
      NoxObject_token* op_token;
      struct NoxObject_AST_node* right;
    } binary;


    // Assignment
    struct {
      Nox_BooleanType is_constant;
      Nox_BooleanType is_declaration;

      struct NoxObject_AST_node* identifier;
      struct NoxObject_AST_node* value;

      Nox_BooleanType explicit_type;
      Nox_ValueType type;
    } assignment;


    // Block
    struct {
      NoxObject_token* brace_token;
      NoxObject_dynamic_array* statements; // Node* array
    } block;


    // If statement
    struct {
      NoxObject_token* if_token;
      NoxObject_token* else_token;
      struct NoxObject_AST_node* condition;
      NoxObject_dynamic_array* then_branch; // Node* array
      NoxObject_dynamic_array* else_branch; // Node* array
    } if_statement;


    // While statement
    struct {
      NoxObject_token* while_token;
      struct NoxObject_AST_node* condition;
      NoxObject_dynamic_array* body; // Node* array
    } while_statement;

    // For statement
    struct {
      NoxObject_token* for_token;

      struct NoxObject_AST_node* init;
      struct NoxObject_AST_node* condition;
      struct NoxObject_AST_node* increment;

      NoxObject_dynamic_array* body; // Node* array
    } for_statement;

  } data;
} NoxObject_AST_node;

  typedef
struct {
  NoxObject_dynamic_array* statements;
} NoxObject_AST_program;

typedef struct {
  size_t loop_depth;
  size_t count;
  size_t pos;
  NoxObject_token* tokens;
  NoxObject_error_context* errors;
  Nox_BooleanType diagnostic;
} NoxObject_parser_info;


/*
Função auxiliar para coleção do
primeiro token de um node
*/
static inline const NoxObject_token*
NoxAST_get_first_token(const NoxObject_AST_node* node) {
  if (node == NULL)
    { return NULL; }

  switch(node->type) {
    case NOX_AST_CONTINUE:   // fall-through
    case NOX_AST_BREAK:      // fall-through
    case NOX_AST_IDENTIFIER: // fall-through
    case NOX_AST_LITERAL: // <--to here
      return node->data.token;

    case NOX_AST_BINARY:
      if (node->data.binary.left == NULL)
        { return NULL; } 
      return NoxAST_get_first_token(
        node->data.binary.left
      );

    case NOX_AST_ASSIGNMENT:
      if (node->data.assignment.identifier == NULL)
        { return NULL; }
      return NoxAST_get_first_token(
        node->data.assignment.identifier
      );

    case NOX_AST_BLOCK:
      return node->data.block.brace_token;

    case NOX_AST_UNARY:
      return node->data.unary.token;

    case NOX_AST_IF:
      return node->data.if_statement.if_token;

    case NOX_AST_WHILE:
      return node->data.while_statement.while_token;

    default: return NULL;
  }
}