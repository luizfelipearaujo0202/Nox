#pragma once

#include "../structures/ast_structures.h"
#include "debug_aux.h"
#include "debug_token.h"


static inline const char* 
  NoxDebug_show_ast_type(const NoxObject_AST_node* n)
  {
  if (n == NULL) return "NULL_NODE";

  switch(n->type) {
    case NOX_AST_LITERAL:     return "AST_LITERAL";
    case NOX_AST_IDENTIFIER:  return "AST_IDENTIFIER";

    case NOX_AST_UNARY:       return "AST_UNARY";
    case NOX_AST_BINARY:      return "AST_BINARY";

    case NOX_AST_ASSIGNMENT:  return "AST_ASSIGNMENT";

    case NOX_AST_IF:          return "AST_IF";
    case NOX_AST_BLOCK:       return "AST_BLOCK";

    case NOX_AST_FOR:         return "FOR";
    case NOX_AST_WHILE:       return "AST_WHILE";
    case NOX_AST_BREAK:       return "AST_BREAK";
    case NOX_AST_CONTINUE:    return "AST_CONTINUE";
    default: return "UNKNOWN_AST_TYPE";
  }
}

static inline const char* 
  NoxDebug_show_ast_operator(const Nox_ASTOperator op) {
  switch (op) {
    case NOX_AST_OP_DIVIDE:        return "AST_DIVIDE";
    case NOX_AST_OP_MINUS:         return "AST_MINUS";
    case NOX_AST_OP_MULTIPLY:      return "AST_MULTIPLY";
    case NOX_AST_OP_PLUS:          return "AST_PLUS";
    case NOX_AST_OP_MODULE:        return "AST_MODULE";

    case NOX_AST_OP_EQUAL:         return "EQUAL";
    case NOX_AST_OP_NOT_EQUAL:     return "NOT_EQUAL";
    case NOX_AST_OP_LESS:          return "LESS";
    case NOX_AST_OP_GREATER:       return "GREATER";
    case NOX_AST_OP_LESS_EQUAL:    return "LESS_EQUAL";
    case NOX_AST_OP_GREATER_EQUAL: return "GREATER_EQUAL";

    case NOX_AST_OP_AND:           return "AND";
    case NOX_AST_OP_OR:            return "OR";
    case NOX_AST_OP_NOT:           return "NOT";
    default: return "UNKNOWN_OPERATOR";
  }
}

static inline const char*
NoxDebug_ast_type_name(Nox_ASTNodeType type) {
  switch (type) {
    case NOX_AST_LITERAL:     return "LITERAL";
    case NOX_AST_IDENTIFIER:  return "IDENTIFIER";

    case NOX_AST_BINARY:      return "BINARY";
    case NOX_AST_UNARY:       return "UNARY";

    case NOX_AST_ASSIGNMENT:  return "ASSIGNMENT";
    
    case NOX_AST_IF:          return "IF";
    case NOX_AST_BLOCK:       return "BLOCK";

    case NOX_AST_FOR:         return "FOR";
    case NOX_AST_WHILE:       return "WHILE";
    case NOX_AST_CONTINUE:    return "CONTINUE";
    case NOX_AST_BREAK:       return "BREAK";
    default:              return "UNKNOWN";
  }
}

static inline const char*
NoxDebug_operator_name(Nox_ASTOperator op) {
  switch (op) {
    case NOX_AST_OP_PLUS:          return "PLUS";
    case NOX_AST_OP_MINUS:         return "MINUS";
    case NOX_AST_OP_MULTIPLY:      return "MULTIPLY";
    case NOX_AST_OP_DIVIDE:        return "DIVIDE";
    case NOX_AST_OP_MODULE:        return "MODULE";

    case NOX_AST_OP_EQUAL:         return "EQUAL";
    case NOX_AST_OP_NOT_EQUAL:     return "NOT_EQUAL";
    case NOX_AST_OP_LESS:          return "LESS";
    case NOX_AST_OP_GREATER:       return "GREATER";
    case NOX_AST_OP_LESS_EQUAL:    return "LESS_EQUAL";
    case NOX_AST_OP_GREATER_EQUAL: return "GREATER_EQUAL";

    case NOX_AST_OP_AND:           return "AND";
    case NOX_AST_OP_OR:            return "OR";
    case NOX_AST_OP_NOT:           return "NOT";

    default: return "UNKNOWN";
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

      break;
    }

    case NOX_AST_ASSIGNMENT: {
      snprintf(
          child_prefix, sizeof(child_prefix),
          "%s%s",
          prefix,
          is_last ? "    " : "│   "
      );

      char buffer[24];

      snprintf(
        buffer,
        sizeof(buffer),
        "Is declaration: %s",
        node->data.assignment.is_declaration
        ? "true" : "false"
      );

      NoxDebug_tree_line(
        caller, child_prefix,
        "├── ",
        buffer
      );

      snprintf(
        buffer,
        sizeof(buffer),
        "Is constant: %s",
        node->data.assignment.is_constant
        ? "true" : "false"
      );

      NoxDebug_tree_line(
        caller, child_prefix,
        "├── ",
        buffer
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

    case NOX_AST_FOR: {
      snprintf(
        child_prefix, sizeof(child_prefix),
        "%s%s",
        prefix,
        is_last ? "    " : "│   "
      );

      // ---- FOR TOKEN ----
      const NoxObject_token* token =
        node->data.for_statement.for_token;

      NoxDebug_tree_line(
        caller, child_prefix,
        "├── ",
        "For Token"
      );

      if (token == NULL) {
        NoxDebug_tree_line(
          caller, child_prefix,
          "│   └── ",
          "NULL_TOKEN"
        );
      }
      else {
        snprintf(
          buffer, sizeof(buffer),
          "Tipo: %s",
          NoxDebug_show_token(token)
        );

        NoxDebug_tree_line(
          caller, child_prefix,
          "│   ├── ",
          buffer
        );

        snprintf(
          buffer, sizeof(buffer),
          "Lexema: \"%.*s\"",
          (int)token->length,
          token->start ? token->start : ""
        );

        NoxDebug_tree_line(
          caller, child_prefix,
          "│   ├── ",
          buffer
        );

        snprintf(
          buffer, sizeof(buffer),
          "Linha: %zu | Coluna: %zu",
          token->line,
          token->column
        );

        NoxDebug_tree_line(
          caller, child_prefix,
          "│   └── ",
          buffer
        );
      }

      // ---- INITIALIZATION ----
      NoxDebug_show_ast_node(
        caller,
        child_prefix,
        "├── ",
        0,
        "Initialization",
        node->data.for_statement.init,
        depth + 1
      );

      // ---- CONDITION ----
      NoxDebug_show_ast_node(
        caller,
        child_prefix,
        "├── ",
        0,
        "Condition",
        node->data.for_statement.condition,
        depth + 1
      );

      // ---- INCREMENT ----
      NoxDebug_show_ast_node(
        caller,
        child_prefix,
        "├── ",
        0,
        "Increment",
        node->data.for_statement.increment,
        depth + 1
      );

      // ---- BODY ----
      NoxDebug_show_ast_array(
        caller,
        child_prefix,
        "└── ",
        "Body",
        node->data.for_statement.body,
        depth + 1
      );

      break;
    }

    case NOX_AST_WHILE: {
      snprintf(
        child_prefix, sizeof(child_prefix),
        "%s%s",
        prefix,
        is_last ? "    " : "│   "
      );

      // ---- WHILE TOKEN ----
      const NoxObject_token* token =
        node->data.while_statement.while_token;

      NoxDebug_tree_line(
        caller, child_prefix,
        "├── ",
        "While Token"
      );

      if (token == NULL) {
        NoxDebug_tree_line(
          caller, child_prefix,
          "│   └── ",
          "NULL_TOKEN"
        );
      }
      else {
        snprintf(
          buffer, sizeof(buffer),
          "Tipo: %s",
          NoxDebug_show_token(token)
        );

        NoxDebug_tree_line(
          caller, child_prefix,
          "│   ├── ",
          buffer
        );

        snprintf(
          buffer, sizeof(buffer),
          "Lexema: \"%.*s\"",
          (int)token->length,
          token->start ? token->start : ""
        );

        NoxDebug_tree_line(
          caller, child_prefix,
          "│   ├── ",
          buffer
        );

        snprintf(
          buffer, sizeof(buffer),
          "Linha: %zu | Coluna: %zu",
          token->line,
          token->column
        );

        NoxDebug_tree_line(
          caller, child_prefix,
          "│   └── ",
          buffer
        );
      }

      // ---- CONDITION ----
      NoxDebug_show_ast_node(
        caller,
        child_prefix,
        "├── ",
        0,
        "Condition",
        node->data.while_statement.condition,
        depth + 1
      );

      // ---- BODY ----
      NoxDebug_show_ast_array(
        caller,
        child_prefix,
        "└── ",
        "Body",
        node->data.while_statement.body,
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