#pragma once

// debug.h

#include "structures/ast_structures.h"
#include "structures/exec_structures.h"
#include "structures/semantic_structures.h"
#include "structures/structures.h"

#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static inline const char* 
  NoxDebug_show_token(const NoxObject_token* t)
  {
  if (t == NULL) return "NULL_TOKEN";
  switch (t->type) {
    case NOX_NEW_LINE:      return "NEW_LINE";
    case NOX_SEMICOLON:     return "SEMICOLON";

    case NOX_PLUS:          return "PLUS";
    case NOX_MINUS:         return "MINUS";
    case NOX_STAR:          return "STAR";
    case NOX_SLASH:         return "SLASH";
    case NOX_PERCENT:       return "PERCENT";

    case NOX_ASSIGN:        return "ASSIGN";
    case NOX_PLUS_ASSIGN:   return "PLUS_ASSIGN";
    case NOX_MINUS_ASSIGN:  return "MINUS_ASSIGN";
    case NOX_STAR_ASSIGN:   return "STAR_ASSIGN";
    case NOX_SLASH_ASSIGN:  return "SLASH_ASSIGN";
    case NOX_PERCENT_ASSIGN:return "PERCENT_ASSIGN";

    case NOX_INCREMENT:     return "INCREMENT";
    case NOX_DECREMENT:     return "DECREMENT";

    case NOX_EQUAL:         return "EQUAL";
    case NOX_NOT_EQUAL:     return "NOT_EQUAL";
    case NOX_LESS:          return "LESS";
    case NOX_LESS_EQUAL:    return "LESS_EQUAL";
    case NOX_GREATER:       return "GREATER";
    case NOX_GREATER_EQUAL: return "GREATER_EQUAL";

    case NOX_LPAREN:        return "LPAREN";
    case NOX_RPAREN:        return "RPAREN";
    case NOX_LBRACE:        return "LBRACE";
    case NOX_RBRACE:        return "RBRACE";
    case NOX_PIPE:          return "PIPE";

    case NOX_LITERAL:       return "LITERAL";
    case NOX_IDENTIFIER:    return "IDENTIFIER";

    case NOX_DECL:          return "DECL";
    case NOX_IF:            return "IF";
    case NOX_ELSE:          return "ELSE";
    case NOX_WHILE:         return "WHILE";
    case NOX_RETURN:        return "RETURN";

    case NOX_AND:           return "AND";
    case NOX_OR:            return "OR";
    case NOX_NOT:           return "NOT";

    case NOX_BREAK:         return "BREAK";
    case NOX_CONTINUE:      return "CONTINUE";

    case NOX_EOF_TOKEN:     return "EOF_TOKEN";
    case NOX_INVALID_TOKEN: return "INVALID";
    default:            return "UNKNOWN_TOKEN";
  }
}


static inline const char*
  NoxDebug_show_logical_symbol(const NoxObject_token* t)
{
  if (t == NULL) return "NULL_TOKEN";
  switch (t->type) {
    case NOX_EQUAL:         return "==";
    case NOX_NOT_EQUAL:     return "!=";
    case NOX_LESS:          return "<";
    case NOX_LESS_EQUAL:    return "<=";
    case NOX_GREATER:       return ">";
    case NOX_GREATER_EQUAL: return ">=";
    default:            return "";
  }
}

static inline const char*
  NoxDebug_show_assignment_symbols(const NoxObject_token* t)
{
  if (t == NULL) return "NULL_TOKEN";

  switch(t->type) {
    case NOX_ASSIGN:         return "=";
    case NOX_PLUS_ASSIGN:    return "+=";
    case NOX_MINUS_ASSIGN:   return "-=";
    case NOX_STAR_ASSIGN:    return "*=";
    case NOX_SLASH_ASSIGN:   return "/=";
    case NOX_PERCENT_ASSIGN: return "%%=";
    default:             return "";
  }
}


static inline const char*
  NoxDebug_show_token_type(const NoxObject_token* t) 
{
  if (t == NULL) return "NULL_TOKEN";
  switch (t->literal_type) {
    case NOX_VALUE_NONE:          return "VALUE_NONE";
    case NOX_VALUE_NULL_LITERAL:  return "VALUE_NULL_LITERAL";
    case NOX_VALUE_INT_LITERAL:   return "VALUE_INT_LITERAL";
    case NOX_VALUE_FLOAT_LITERAL: return "VALUE_FLOAT_LITERAL";
    case NOX_VALUE_STRING_LITERAL:return "VALUE_STRING_LITERAL";
    case NOX_VALUE_TRUE:          return "VALUE_TRUE";
    case NOX_VALUE_FALSE:         return "VALUE_FALSE";
    default:                  return "UNKNOWN_TYPE";
  }
}

static inline const char* 
  NoxDebug_show_ast_type(const NoxObject_AST_node* n)
  {
  if (n == NULL) return "NULL_NODE";

  switch(n->type) {
    case NOX_AST_LITERAL:     return "AST_LITERAL";
    case NOX_AST_IDENTIFIER:  return "AST_IDENTIFIER";
    case NOX_AST_UNARY:       return "AST_UNARY";
    case NOX_AST_BINARY:      return "AST_BINARY";
    case NOX_AST_BLOCK:       return "AST_BLOCK";
    case NOX_AST_ASSIGNMENT:  return "AST_ASSIGNMENT";
    case NOX_AST_IF:          return "AST_IF";
    case NOX_AST_WHILE:       return "AST_WHILE";
    case NOX_AST_BREAK:       return "AST_BREAK";
    case NOX_AST_CONTINUE:    return "AST_CONTINUE";
    default: return "UNKNOWN_AST_TYPE";
  }
}

static inline const char* 
  NoxDebug_show_ast_operator(const Nox_ASTOperator op) {
  switch (op) {
    case NOX_AST_DIVIDE:        return "AST_DIVIDE";
    case NOX_AST_MINUS:         return "AST_MINUS";
    case NOX_AST_MULTIPLY:      return "AST_MULTIPLY";
    case NOX_AST_PLUS:          return "AST_PLUS";
    case NOX_AST_MODULE:        return "AST_MODULE";

    case NOX_AST_EQUAL:         return "EQUAL";
    case NOX_AST_NOT_EQUAL:     return "NOT_EQUAL";
    case NOX_AST_LESS:          return "LESS";
    case NOX_AST_GREATER:       return "GREATER";
    case NOX_AST_LESS_EQUAL:    return "LESS_EQUAL";
    case NOX_AST_GREATER_EQUAL: return "GREATER_EQUAL";

    case NOX_AST_AND:           return "AND";
    case NOX_AST_OR:            return "OR";
    case NOX_AST_NOT:           return "NOT";
    default: return "UNKNOWN_OPERATOR";
  }
}

static inline const char* 
  NoxDebug_show_calc_status(const Nox_CalcStatus s)
  {
  switch (s) {
    case NOX_CALC_OK: return "CALC_OK";
    case NOX_CALC_INVALID_ACCESS:     return "CALC_INVALID_ACCESS";
    case NOX_CALC_INVALID_AST_TYPE:   return "CALC_INVALID_AST_TYPE";
    case NOX_CALC_INVALID_EXPRESSION: return "CALC_INVALID_EXPRESSION";
    case NOX_CALC_OUT_OF_MEMORY:      return "CALC_OUT_OF_MEMORY";
    case NOX_CALC_A_NOT_NUMBER:       return "CALC_A_NOT_NUMBER";
    case NOX_CALC_B_NOT_NUMBER:       return "CALC_B_NOT_NUMBER";
    case NOX_CALC_DIVISION_BY_ZERO:   return "CALC_DIVISION_BY_ZERO";
    default:                      return "UNKNOWN_CALC_STATUS";
  }
}


/*
 * DEBUG TREE HELPERS
 */

static inline void
NoxDebug_tree_line(
  const char* caller,
  const char* prefix,
  const char* branch,
  const char* content
) {
  NOX_DEBUG_LOG(
    NOX_DEBUG_DRAW,
    "DEBUG",
    caller,
    "%s%s%s\n",
    prefix,
    branch,
    content
  );
}

static inline const char*
NoxDebug_value_type_name(Nox_ValueType type) {
  switch (type) {
    case NOX_NONE_VALUE:   return "NONE";
    case NOX_NULL_VALUE:   return "NULL";
    case NOX_INT_VALUE:    return "INT";
    case NOX_FLOAT_VALUE:  return "FLOAT";
    case NOX_STRING_VALUE: return "STRING";
    case NOX_BOOL_VALUE:   return "BOOL";
    case NOX_INVALID_VALUE:return "INVALID";
    default:           return "UNKNOWN";
  }
}

static inline const char*
NoxDebug_value_type_name_lower(Nox_ValueType type) {
  switch (type) {
    case NOX_NONE_VALUE:   return "none";
    case NOX_NULL_VALUE:   return "null";
    case NOX_INT_VALUE:    return "int";
    case NOX_FLOAT_VALUE:  return "float";
    case NOX_STRING_VALUE: return "string";
    case NOX_BOOL_VALUE:   return "bool";
    case NOX_INVALID_VALUE:return "invalid";
    default:           return "unknown";
  }
}


static inline const char*
NoxDebug_ast_type_name(Nox_ASTNodeType type) {
  switch (type) {
    case NOX_AST_LITERAL:     return "LITERAL";
    case NOX_AST_IDENTIFIER:  return "IDENTIFIER";
    case NOX_AST_BINARY:      return "BINARY";
    case NOX_AST_BLOCK:       return "BLOCK";
    case NOX_AST_UNARY:       return "UNARY";
    case NOX_AST_ASSIGNMENT:  return "ASSIGNMENT";
    case NOX_AST_IF:          return "IF";
    case NOX_AST_WHILE:       return "WHILE";
    case NOX_AST_CONTINUE:    return "CONTINUE";
    case NOX_AST_BREAK:       return "BREAK";
    default:              return "UNKNOWN";
  }
}

static inline const char*
NoxDebug_operator_name(Nox_ASTOperator op) {
  switch (op) {
    case NOX_AST_PLUS:          return "PLUS";
    case NOX_AST_MINUS:         return "MINUS";
    case NOX_AST_MULTIPLY:      return "MULTIPLY";
    case NOX_AST_DIVIDE:        return "DIVIDE";
    case NOX_AST_MODULE:        return "MODULE";

    case NOX_AST_EQUAL:         return "EQUAL";
    case NOX_AST_NOT_EQUAL:     return "NOT_EQUAL";
    case NOX_AST_LESS:          return "LESS";
    case NOX_AST_GREATER:       return "GREATER";
    case NOX_AST_LESS_EQUAL:    return "LESS_EQUAL";
    case NOX_AST_GREATER_EQUAL: return "GREATER_EQUAL";

    case NOX_AST_AND:           return "AND";
    case NOX_AST_OR:            return "OR";
    case NOX_AST_NOT:           return "NOT";

    default: return "UNKNOWN";
  }
}

static inline const char*
NoxDebug_token_type_name(Nox_TokenType type) {
  NoxObject_token t = {.type = type};
  return NoxDebug_show_token(&t);
}

static inline const char*
NoxDebug_literal_type_name(Nox_TokenLiteralType type) {
  switch (type) {
    case NOX_VALUE_NONE:          return "NONE";
    case NOX_VALUE_INT_LITERAL:   return "INT";
    case NOX_VALUE_FLOAT_LITERAL: return "FLOAT";
    case NOX_VALUE_STRING_LITERAL:return "STRING";
    case NOX_VALUE_TRUE:          return "TRUE";
    case NOX_VALUE_FALSE:         return "FALSE";
    case NOX_VALUE_NULL_LITERAL:  return "NULL";
    default:                  return "UNKNOWN";
  }
}

static inline const char*
NoxDebug_literal_type_name_lower(Nox_TokenLiteralType type) {
  switch (type) {
    case NOX_VALUE_NONE:          return "none";
    case NOX_VALUE_INT_LITERAL:   return "int";
    case NOX_VALUE_FLOAT_LITERAL: return "float";
    case NOX_VALUE_STRING_LITERAL:return "string";
    case NOX_VALUE_TRUE:          return "true";
    case NOX_VALUE_FALSE:         return "false";
    case NOX_VALUE_NULL_LITERAL:  return "null";
    default:                  return "unknown";
  }
}

/*
 * VARIABLE
 */

static inline void
NoxDebug_show_var_internal(
  const char* caller,
  const char* prefix,
  const char* branch,
  const NoxLangObject_variable* var
) {
  char buffer[256];

  NoxDebug_tree_line(
    caller, prefix, branch, "Variável"
  );

  if (var == NULL) {
    NoxDebug_tree_line(
      caller, prefix, "    ", "NULL"
    );
    return;
  }

  snprintf(
    buffer, sizeof(buffer),
    "Nome: \"%s\"",
    var->name ? var->name : "(null)"
  );

  NoxDebug_tree_line(
    caller, prefix, "    ├── ", "Identificador"
  );

  NoxDebug_tree_line(
    caller, prefix, "    │   ├── ", buffer
  );

  snprintf(
    buffer, sizeof(buffer),
    "Endereço: %p",
    (void*)var
  );

  NoxDebug_tree_line(
    caller, prefix, "    │   ├── ", buffer
  );

  snprintf(
    buffer, sizeof(buffer),
    "Ponteiro do nome: %p",
    (void*)var->name
  );

  NoxDebug_tree_line(
    caller, prefix, "    │   └── ", buffer
  );

  NoxDebug_tree_line(
    caller, prefix, "    ├── ", "Configuração"
  );

  snprintf(
    buffer, sizeof(buffer),
    "Tipo explícito: %s",
    var->explicit_type
        ? "TRUE"
        : "FALSE"
  );

  if (!var->explicit_type) {
    NoxDebug_tree_line(
      caller, prefix, "    │   └── ", buffer
    );
  } else {
    NoxDebug_tree_line(
      caller, prefix, "    │   ├── ", buffer
    );

    snprintf(
      buffer, sizeof(buffer),
      "Tipo declarado: %s",
      NoxDebug_value_type_name(var->declared_type)
    );

    NoxDebug_tree_line(
      caller, prefix, "    │   └── ", buffer
    );
  }

  NoxDebug_tree_line(
    caller, prefix, "    └── ", "Valor"
  );

  if (var->value == NULL) {
    NoxDebug_tree_line(
        caller, prefix, "        └── ",
        "Valor: NULL"
    );
    return;
  }

  snprintf(
    buffer, sizeof(buffer),
    "Endereço: %p",
    (void*)var->value
  );

  NoxDebug_tree_line(
    caller, prefix, "        ├── ", "Estrutura"
  );

  NoxDebug_tree_line(
    caller, prefix, "        │   └── ",
      buffer
  );

  snprintf(
    buffer, sizeof(buffer),
    "Ref count: %zu",
    var->value->ref_count
  );

  NoxDebug_tree_line(
    caller, prefix, "        ├── ", buffer
  );

  NoxDebug_tree_line(
    caller, prefix, "        ├── ", "Tipo"
  );

  snprintf(
    buffer, sizeof(buffer),
    "Tipo geral: %s",
    NoxDebug_value_type_name(var->value->type)
  );

  NoxDebug_tree_line(
    caller, prefix, "        │   └── ", buffer
  );

  NoxDebug_tree_line(
    caller, prefix, "        └── ", "Conteúdo"
  );

  switch (var->value->type) {
    case NOX_INT_VALUE:
        snprintf(
            buffer, sizeof(buffer),
            "Valor: %ld",
            var->value->data.v_int
        );
        break;

    case NOX_FLOAT_VALUE:
        snprintf(
            buffer, sizeof(buffer),
            "Valor: %.17g",
            var->value->data.v_float
        );
        break;

    case NOX_STRING_VALUE:
        snprintf(
            buffer, sizeof(buffer),
            "Valor: %s",
            var->value->data.v_string
                ? var->value->data.v_string
                : "(null)"
        );
        break;

    case NOX_BOOL_VALUE:
        snprintf(
            buffer, sizeof(buffer),
            "Valor: %s",
            var->value->data.v_bool
                ? "TRUE"
                : "FALSE"
        );
        break;

    case NOX_NONE_VALUE:
        snprintf(buffer, sizeof(buffer), "Valor: NONE");
        break;

    case NOX_NULL_VALUE:
        snprintf(buffer, sizeof(buffer), "Valor: NULL");
        break;

    case NOX_INVALID_VALUE:
        snprintf(buffer, sizeof(buffer), "Valor: INVALID");
        break;

    default:
        snprintf(buffer, sizeof(buffer), "Valor: UNKNOWN");
        break;
  }

  NoxDebug_tree_line(
      caller, prefix, "            └── ", buffer
  );
}

static inline void
NoxDebug_show_var(const NoxLangObject_variable* var) {
  NoxDebug_show_var_internal(
      __func__, "", "", var
  );
}

/*
 * HASH TABLE
 */

static inline void
NoxDebug_show_table(
    const NoxObject_hash_table* table
) {
  char buffer[256];

  const char* caller = __func__;

  NoxDebug_tree_line(
      caller, "", "", "Hash Table"
  );

  if (table == NULL) {
    NoxDebug_tree_line(
        caller, "", "└── ", "NULL"
    );
    return;
  }

  snprintf(
      buffer, sizeof(buffer),
      "Endereço: %p",
      (void*)table
  );

  NoxDebug_tree_line(
      caller, "", "├── ", buffer
  );

  snprintf(
      buffer, sizeof(buffer),
      "Capacidade: %zu",
      table->capacity
  );

  NoxDebug_tree_line(
      caller, "", "├── ", buffer
  );

  snprintf(
      buffer, sizeof(buffer),
      "Elementos: %zu",
      table->count
  );

  NoxDebug_tree_line(
      caller, "", "├── ", buffer
  );

  snprintf(
      buffer, sizeof(buffer),
      "Tamanho inicial do bucket: %zu",
      table->bucket_size
  );

  NoxDebug_tree_line(
      caller, "", "├── ", buffer
  );

  snprintf(
      buffer, sizeof(buffer),
      "Limite por bucket: %zu",
      table->max_bucket_size
  );

  NoxDebug_tree_line(
      caller, "", "└── ", "Buckets"
  );

  if (table->buckets == NULL) {
    NoxDebug_tree_line(
        caller, "", "    └── ", "NULL"
    );
    return;
  }

  for (size_t i = 0; i < table->capacity; i++) {
    const NoxLangObject_variable* current = table->buckets[i];

    snprintf(
        buffer, sizeof(buffer),
        "[%zu]",
        i
    );

    NoxDebug_tree_line(
        caller, "    ",
        i == table->capacity - 1
            ? "└── "
            : "├── ",
        buffer
    );

    if (current == NULL) {
      NoxDebug_tree_line(
          caller, "    ",
          i == table->capacity - 1
              ? "    "
              : "│   ",
          "EMPTY"
      );
      continue;
    }

    size_t chain_index = 0;

    while (current != NULL) {
      snprintf(
          buffer, sizeof(buffer),
          "Node %zu: \"%s\" | %p",
          chain_index,
          current->name ? current->name : "(null)",
          (void*)current
      );

      NoxDebug_tree_line(
          caller, "    ",
          current->next ? "│   ├── " : "│   └── ",
          buffer
      );

      current = current->next;
      chain_index++;
    }
  }
}




/*
 * AST
 */

static inline void
NoxDebug_show_ast_node(
  const char* caller,
  const char* prefix,
  const char* branch,
  int is_last,
  const char* label,
  const NoxObject_AST_node* node,
  size_t depth
);

static inline void
NoxDebug_show_ast_array(
    const char* caller,
    const char* prefix,
    const char* branch,
    const char* label,
    const NoxObject_dynamic_array* arr,
    size_t depth
) {
  char buffer[256];
  char child_prefix[512];

  NoxDebug_tree_line(
    caller, prefix, branch, label
  );

  if (arr == NULL) {
    NoxDebug_tree_line(
      caller, prefix, "    └── ", "NULL"
    );
    return;
  }

  if (arr->data == NULL ||
    arr->element_size < sizeof(NoxObject_AST_node*)) {
    NoxDebug_tree_line(
      caller, prefix, "    └── ",
      "Invalid AST array"
    );
    return;
  }

  snprintf(
    buffer, sizeof(buffer),
    "Statements: %zu",
    arr->count
  );

  NoxDebug_tree_line(
    caller, prefix, "    ├── ", buffer
  );

  NoxObject_AST_node** nodes =
    (NoxObject_AST_node**)arr->data;

  snprintf(
    child_prefix, sizeof(child_prefix),
    "%s    ",
    prefix
  );

  for (size_t i = 0; i < arr->count; i++) {
    snprintf(
      buffer, sizeof(buffer),
      "Statement [%zu]",
      i
    );

    NoxDebug_show_ast_node(
      caller,
      child_prefix,
      i == arr->count - 1
          ? "└── "
          : "├── ",
      i == arr->count - 1,
      buffer,
      nodes[i],
        depth + 1
    );
  }
}

static inline void
NoxDebug_show_ast_node(
    const char* caller,
    const char* prefix,
    const char* branch,
    int is_last,
    const char* label,
    const NoxObject_AST_node* node,
    size_t depth
) {
  char buffer[256];
  char child_prefix[512];

  NoxDebug_tree_line(
      caller, prefix, branch, label
  );

  if (node == NULL) {
    NoxDebug_tree_line(
        caller, prefix, "    └── ", "NULL"
    );
    return;
  }

  if (depth >= 128) {
    NoxDebug_tree_line(
        caller, prefix, "    └── ",
        "Maximum recursion depth reached"
    );
    return;
  }

  snprintf(
      buffer, sizeof(buffer),
      "Tipo: %s (%d)",
      NoxDebug_ast_type_name(node->type),
      (int)node->type
  );

  NoxDebug_tree_line(
      caller, prefix, "    ├── ", buffer
  );

  switch (node->type) {
    case NOX_AST_LITERAL:
    case NOX_AST_IDENTIFIER: {
      const NoxObject_token* token = node->data.token;

      if (token == NULL) {
        NoxDebug_tree_line(
            caller, prefix, "    └── ",
            "Token: NULL"
        );
        break;
      }

      snprintf(
          buffer, sizeof(buffer),
          "Endereço: %p",
          (void*)token
      );

      NoxDebug_tree_line(
          caller, prefix, "    ├── ", "Token"
      );

      NoxDebug_tree_line(
          caller, prefix, "    │   ├── ", buffer
      );

      snprintf(
          buffer, sizeof(buffer),
          "Tipo: %s",
          NoxDebug_token_type_name(token->type)
      );

      NoxDebug_tree_line(
          caller, prefix, "    │   ├── ", buffer
      );

      snprintf(
          buffer, sizeof(buffer),
          "Tipo literal: %s",
          NoxDebug_literal_type_name(
              token->literal_type
          )
      );

      NoxDebug_tree_line(
          caller, prefix, "    │   ├── ", buffer
      );

      snprintf(
          buffer, sizeof(buffer),
          "Lexema: \"%.*s\"",
          (int)token->length,
          token->start ? token->start : ""
      );

      NoxDebug_tree_line(
          caller, prefix, "    │   ├── ", buffer
      );

      snprintf(
          buffer, sizeof(buffer),
          "Linha: %zu | Coluna: %zu",
          token->line,
          token->column
      );

      NoxDebug_tree_line(
          caller, prefix, "    │   └── ", buffer
      );

      break;
    }

    case NOX_AST_BINARY: {
      snprintf(
          buffer, sizeof(buffer),
          "Operador: %s",
          NoxDebug_operator_name(
              node->data.binary.op
          )
      );

      NoxDebug_tree_line(
          caller, prefix, "    ├── ", buffer
      );

      snprintf(
          child_prefix, sizeof(child_prefix),
          "%s%s",
          prefix,
          is_last ? "    " : "│   "
      );

      NoxDebug_show_ast_node(
          caller,
          child_prefix,
          "├── ",
          0,
          "Left",
          node->data.binary.left,
          depth + 1
      );

      NoxDebug_show_ast_node(
          caller,
          child_prefix,
          "└── ",
          1,
          "Right",
          node->data.binary.right,
          depth + 1
      );

      break;
    }

    case NOX_AST_BLOCK: {
      snprintf(
          child_prefix, sizeof(child_prefix),
          "%s%s",
          prefix,
          is_last ? "    " : "│   "
      );

      NoxDebug_show_ast_array(
        caller,
        child_prefix,
        "├── ",
        "Statements",
        node->data.block.statements,
        depth + 1
      );
    } break;

    case NOX_AST_ASSIGNMENT: {
      snprintf(
          child_prefix, sizeof(child_prefix),
          "%s%s",
          prefix,
          is_last ? "    " : "│   "
      );

      NoxDebug_show_ast_node(
          caller,
          child_prefix,
          "├── ",
          0,
          "Identifier",
          node->data.assignment.identifier,
          depth + 1
      );

      NoxDebug_show_ast_node(
          caller,
          child_prefix,
          "└── ",
          1,
          "Value",
          node->data.assignment.value,
          depth + 1
      );

      break;
    }

    case NOX_AST_UNARY: {
      /*
       * Armadilha da union: só data.unary é válido aqui; ler binary/op
       * neste nó interpreta o token da unária como operador binário.
       */
      snprintf(
          buffer, sizeof(buffer),
          "Operador: %s",
          NoxDebug_operator_name(
              node->data.unary.operand
          )
      );

      NoxDebug_tree_line(
          caller, prefix, "    ├── ", buffer
      );

      snprintf(
          child_prefix, sizeof(child_prefix),
          "%s%s",
          prefix,
          is_last ? "    " : "│   "
      );

      NoxDebug_show_ast_node(
          caller,
          child_prefix,
          "└── ",
          1,
          "Operation",
          node->data.unary.operation,
          depth + 1
      );
      break;
    }


    case NOX_AST_IF: {
        snprintf(
            child_prefix, sizeof(child_prefix),
            "%s%s",
            prefix,
            is_last ? "    " : "│   "
        );

        NoxDebug_show_ast_node(
            caller,
            child_prefix,
            "├── ",
            0,
            "Condition",
            node->data.if_statement.condition,
            depth + 1
        );

        NoxDebug_show_ast_array(
            caller,
            child_prefix,
            "├── ",
            "Then Branch",
            node->data.if_statement.then_branch,
            depth + 1
        );

        NoxDebug_show_ast_array(
            caller,
            child_prefix,
            "└── ",
            "Else Branch",
            node->data.if_statement.else_branch,
            depth + 1
        );

        break;
    }

    default:
      NoxDebug_tree_line(
          caller, prefix, "    └── ",
          "Unknown AST node"
      );
      break;
  }
}

static inline void
NoxDebug_show_ast(const NoxObject_AST_node* node) {
  NoxDebug_show_ast_node(
      __func__,
      "",
      "",
      1,
      "AST_NODE",
      node,
      0
  );
}

/*
 * AST PROGRAM
 */

static inline void
NoxDebug_show_program(
    const NoxObject_AST_program* program
) {
  char buffer[256];

  const char* caller = __func__;

  NoxDebug_tree_line(
      caller, "", "", "AST_PROGRAM"
  );

  if (program == NULL) {
    NoxDebug_tree_line(
        caller, "", "└── ", "NULL"
    );
    return;
  }

  snprintf(
      buffer, sizeof(buffer),
      "Endereço: %p",
      (void*)program
  );

  NoxDebug_tree_line(
      caller, "", "├── ", buffer
  );

  if (program->statements == NULL) {
    NoxDebug_tree_line(
        caller, "", "└── ",
        "Statements: NULL"
    );
    return;
  }

  const NoxObject_dynamic_array* arr = program->statements;

  snprintf(
      buffer, sizeof(buffer),
      "Statements: %zu",
      arr->count
  );

  NoxDebug_tree_line(
      caller, "", "├── ", buffer
  );

  if (arr->data == NULL ||
      arr->element_size < sizeof(NoxObject_AST_node*)) {
    NoxDebug_tree_line(
        caller, "", "└── ",
        "Invalid statements array"
    );
    return;
  }

  NoxDebug_tree_line(
      caller, "", "└── ", "Nodes"
  );

  NoxObject_AST_node** nodes =
      (NoxObject_AST_node**)arr->data;

  for (size_t i = 0; i < arr->count; i++) {
    snprintf(
        buffer, sizeof(buffer),
        "Statement [%zu]",
        i
    );

    NoxDebug_show_ast_node(
        caller,
        "    ",
        i == arr->count - 1 ? "└── " : "├── ",
        i == arr->count - 1,
        buffer,
        nodes[i],
        0
    );
  }
}



static inline void
  NoxDebug_show_visit_result
  (NoxObject_semantic_visit_result r) {
  char buffer[256];
  const char* fn = __func__;

  NoxDebug_tree_line(
      fn, "", "", "VISIT_RESULT"
  );

  snprintf(
    buffer,
    sizeof(buffer),
    "type: %s",
    NoxDebug_ast_type_name(r.type)
  );

  NoxDebug_tree_line(
    fn, "", "├── ", buffer
  );

  /* Every visit result carries the inferred type now. */
  snprintf(
    buffer,
    sizeof(buffer),
    "type inferred: %s",
    NoxDebug_value_type_name(r.type_inferred)
  );

  NoxDebug_tree_line(
    fn, "", "├── ", buffer
  );

  /* Eval field debug */
  NoxDebug_tree_line(
    fn, "", "├── ", "eval"
  );

  snprintf(
    buffer,
    sizeof(buffer),
    "had_fatal: %s",
    r.eval.had_fatal ? "true" : "false"
  );

  NoxDebug_tree_line(
    fn, "│   ", "├── ", buffer
  );

  snprintf(
    buffer,
    sizeof(buffer),
    "result: %s",
    r.eval.result ? "true" : "false"
  );

  NoxDebug_tree_line(
    fn, "│   ", "└── ", buffer
  );

  /* Data field debug */
  NoxDebug_tree_line(
    fn, "", "└── ", "data"
  );

  if (
    r.type == NOX_AST_BREAK ||
    r.type == NOX_AST_CONTINUE ||
    r.type == NOX_AST_LITERAL ||
    r.type == NOX_AST_IDENTIFIER
  ) {
    snprintf(
      buffer,
      sizeof(buffer),
      "token: %s",
      r.data.token ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "   ", "└── ", buffer
    );

    return;
  }

  char field[64];

  switch (r.type) {
    case NOX_AST_UNARY: {
      snprintf(
        field,
        sizeof(field),
        "unary"
      );
      break;
    }

    case NOX_AST_BINARY: {
      snprintf(
        field,
        sizeof(field),
        "binary"
      );
      break;
    }

    case NOX_AST_ASSIGNMENT: {
      snprintf(
        field,
        sizeof(field),
        "assignment"
      );
      break;
    }

    case NOX_AST_BLOCK: {
      snprintf(
        field,
        sizeof(field),
        "block"
      );
      break;
    }

    case NOX_AST_IF: {
      snprintf(
        field,
        sizeof(field),
        "if_statement"
      );
      break;
    }

    case NOX_AST_WHILE: {
      snprintf(
        field,
        sizeof(field),
        "while_statement"
      );
      break;
    }

    default: return;
  }

  snprintf(
    buffer,
    sizeof(buffer),
    "field: %s",
    field
  );

  NoxDebug_tree_line(
    fn, "   ", "├── ", buffer
  );

  if (r.type == NOX_AST_UNARY) {
    snprintf(
      buffer,
      sizeof(buffer),
      "token: %s",
      r.data.unary.token ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "    ", "├── ", buffer
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "operation"
    );

    NoxDebug_tree_line(
      fn, "    ", "└── ", buffer
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "had_fatal: %s",
      r.data.unary.operation.had_fatal
      ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "        ", "├── ", buffer
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "result: %s",
      r.data.unary.operation.result
      ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "        ", "└── ", buffer
    );
  }

  else if (r.type == NOX_AST_BINARY) {
    // Operator
    snprintf(
      buffer,
      sizeof(buffer),
      "op: %s",
      r.data.binary.op ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "    ", "├── ", buffer
    );

    // Left
    NoxDebug_tree_line(
      fn, "    ", "├── ", "left"
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "had_fatal: %s",
      r.data.binary.left.had_fatal
      ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "    │   ", "├── ", buffer
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "result: %s",
      r.data.binary.left.result
      ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "    │   ", "└── ", buffer
    );

    // Right
    NoxDebug_tree_line(
      fn, "    ", "└── ", "right"
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "had_fatal: %s",
      r.data.binary.right.had_fatal
      ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "        ", "├── ", buffer
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "result: %s",
      r.data.binary.right.result
      ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "        ", "└── ", buffer
    );
  }

  else if (r.type == NOX_AST_ASSIGNMENT) {
    // Identifier Type
    snprintf(
      buffer,
      sizeof(buffer),
      "identifier type: %s",
      NoxDebug_value_type_name(r.data.assignment.identifier_type)
    );

    NoxDebug_tree_line(
      fn, "    ", "├── ", buffer
    );

    // Identifier
    NoxDebug_tree_line(
      fn, "    ", "├── ", "identifier"
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "had_fatal: %s",
      r.data.assignment.identifier.had_fatal
      ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "    │   ", "├── ", buffer
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "result: %s",
      r.data.assignment.identifier.result
      ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "    │   ", "└── ", buffer
    );

    // Value
    NoxDebug_tree_line(
      fn, "    ", "├── ", "value"
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "had_fatal: %s",
      r.data.assignment.value.had_fatal
      ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "    │   ", "├── ", buffer
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "result: %s",
      r.data.assignment.value.result
      ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "    │   ", "└── ", buffer
    );
  }

  else if (r.type == NOX_AST_BLOCK) {
    snprintf(
      buffer,
      sizeof(buffer),
      "token: %s",
      r.data.block.brace_token ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "    ", "├── ", buffer
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "statements"
    );

    NoxDebug_tree_line(
      fn, "    ", "└── ", buffer
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "had_fatal: %s",
      r.data.block.statements.had_fatal
      ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "        ", "├── ", buffer
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "result: %s",
      r.data.block.statements.result
      ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "        ", "└── ", buffer
    );
  }

  else if (r.type == NOX_AST_IF) {
    // If token
    snprintf(
      buffer,
      sizeof(buffer),
      "if_token: %s",
      r.data.if_statement.if_token
      ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "    ", "├── ", buffer
    );

    // If condition
    NoxDebug_tree_line(
      fn, "    ", "├── ", "condition"
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "had_fatal: %s",
      r.data.if_statement.condition.had_fatal
      ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "    │   ", "├── ", buffer
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "result: %s",
      r.data.if_statement.condition.result
      ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "    │   ", "└── ",buffer
    );

    // Then branch
    NoxDebug_tree_line(
      fn, "    ", 
      (r.data.if_statement.else_token
      ? "├── "
      : "└── "),
      "then_branch"
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "had_fatal: %s",
      r.data.if_statement.then_branch.had_fatal
      ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, 
      (r.data.if_statement.else_token
      ? "    │   "
      : "        "),
      "├── ", buffer
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "result: %s",
      r.data.if_statement.then_branch.result
      ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, 
      (r.data.if_statement.else_token
      ? "    │   "
      : "        "),
      "└── ",buffer
    );
    if (!r.data.if_statement.else_token)
      { return; }

    // else token
    snprintf(
      buffer,
      sizeof(buffer),
      "else_token: %s",
      r.data.if_statement.else_token
      ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "    ", "├── ", buffer
    );


    // Else branch
    NoxDebug_tree_line(
      fn, "    ", "└── ", "else_branch"
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "had_fatal: %s",
      r.data.if_statement.else_branch.had_fatal
      ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "        ", "├── ", buffer
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "result: %s",
      r.data.if_statement.else_branch.result
      ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "        ", "└── ", buffer
    );
  }

  else if (r.type == NOX_AST_WHILE) {
    // while token
    snprintf(
      buffer,
      sizeof(buffer),
      "token: %s",
      r.data.while_statement.while_token 
      ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "    ", "├── ", buffer
    );

    // condition
    NoxDebug_tree_line(
      fn, "    ", "├── ", "condition"
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "had_fatal: %s",
      r.data.while_statement.condition.had_fatal
      ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "    │   ", "├── ", buffer
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "result: %s",
      r.data.while_statement.condition.result
      ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "    │   ", "└── ", buffer
    );

    // Body
    NoxDebug_tree_line(
      fn, "    ", "└── ", "body"
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "had_fatal: %s",
      r.data.while_statement.body.had_fatal
      ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "        ", "├── ", buffer
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "result: %s",
      r.data.while_statement.body.result
      ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "        ", "└── ", buffer
    );
  }
}