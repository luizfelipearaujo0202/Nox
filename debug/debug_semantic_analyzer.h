#pragma once

#include "../structures/sema_structures.h"
#include "debug_ast.h"
#include "debug_aux.h"
#include "debug_exec.h"

static inline const char*
  NoxDebug_show_declaration_result
  (Nox_SemanticDeclarationResult r) {
  switch (r) {
    case NOX_DECL_RES_REDECLARED:
      return "REDECLARED";

    case NOX_DECL_RES_DECLARED:
      return "DECLARED";

    case NOX_DECL_RES_INHERITED:
      return "INHERITED";

    case NOX_DECL_RES_REASSIGNED:
      return "REASSIGNED";

    case NOX_DECL_RES_ERROR:  
      return "ERROR";

    default:
      return "UNKNOWN_RESULT";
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

    case NOX_AST_FOR: {
      snprintf(
        field,
        sizeof(field),
        "for_statement"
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
    fn, "    ", "├── ", buffer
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

  else if (r.type == NOX_AST_FOR) {
    // For token
    snprintf(
      buffer,
      sizeof(buffer),
      "for_token: %s",
      r.data.for_statement.for_token
        ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "    ", "├── ", buffer
    );

    // Init
    NoxDebug_tree_line(
      fn, "    ", "├── ", "init"
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "had_fatal: %s",
      r.data.for_statement.init.had_fatal
        ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "    │   ", "├── ", buffer
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "result: %s",
      r.data.for_statement.init.result
        ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "    │   ", "└── ", buffer
    );

    // Condition
    NoxDebug_tree_line(
      fn, "    ", "├── ", "condition"
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "had_fatal: %s",
      r.data.for_statement.condition.had_fatal
        ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "    │   ", "├── ", buffer
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "result: %s",
      r.data.for_statement.condition.result
        ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "    │   ", "└── ", buffer
    );

    // Increment
    NoxDebug_tree_line(
      fn, "    ", "├── ", "increment"
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "had_fatal: %s",
      r.data.for_statement.increment.had_fatal
        ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "    │   ", "├── ", buffer
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "result: %s",
      r.data.for_statement.increment.result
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
      r.data.for_statement.body.had_fatal
        ? "true" : "false"
    );

    NoxDebug_tree_line(
      fn, "        ", "├── ", buffer
    );

    snprintf(
      buffer,
      sizeof(buffer),
      "result: %s",
      r.data.for_statement.body.result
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