#pragma once

#include "../structures/structures.h"
#include "../structures/ast_structures.h"
#include "../structures/bc_structures.h"

#include "bc_aux.h"
#include "bc_expr.h"
#include <string.h>
#include <stdio.h>
#include <stddef.h>

static inline Nox_BooleanType
  NoxBCCompiler_compile_literal
  (const NoxObject_AST_node* n) {
  NOX_BCCOMPILER_EVALUATE(NOX_BOOL_FALSE);

  if (n == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (n->type != NOX_AST_LITERAL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node type != AST_LITERAL\n"
    );
    return NOX_BOOL_FALSE;
  }

  if (n->data.token == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "token = NULL\n"
    );
    return NOX_BOOL_FALSE;
  }

  if (n->data.token->start == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "token start = NULL\n"
    );
    return NOX_BOOL_FALSE;
  }

  NoxObject_bytecode_instr instr;

  instr.opcode = NOX_BC_PUSH;

  instr.second.type = NOX_BC_OPERAND_UNUSED;
  instr.second.data.unused.unused = 0;

  int size = snprintf(
    NULL, 0, 
    "%.*s",
    (int)n->data.token->length,
    n->data.token->start
  );

  if (n->data.token->type == NOX_MINUS) {
    size = snprintf(
      NULL, 0,
      "%.*s",
      (int)n->data.token->length - 1,
      n->data.token->start + 1
    );
  }

  char buffer[size + 1];

  if (n->data.token->type == NOX_MINUS) {
    snprintf(
      buffer,
      sizeof(buffer),
      "%.*s",
      (int)n->data.token->length - 1,
      n->data.token->start + 1
    );
  }
  else {
    snprintf(
      buffer,
      sizeof(buffer),
      "%.*s",
      (int)n->data.token->length,
      n->data.token->start
    );
  }


  switch (n->data.token->literal_type) {
    case NOX_VALUE_TRUE: {
      instr.first.type = NOX_BC_OPERAND_BOOL;
      instr.first.data.boolean.value = NOX_BOOL_TRUE;
    } break;

    case NOX_VALUE_FALSE: {
      instr.first.type = NOX_BC_OPERAND_BOOL;
      instr.first.data.boolean.value = NOX_BOOL_TRUE;
    } break;

    case NOX_VALUE_INT_LITERAL: {
      instr.first.type = NOX_BC_OPERAND_INTEGER;
      instr.first.data.integer.value = strtol(buffer, NULL, 10);
    } break;

    case NOX_VALUE_FLOAT_LITERAL: {
      instr.first.type = NOX_BC_OPERAND_FLOATING;
      instr.first.data.floating.value = strtod(buffer, NULL);
    } break;

    case NOX_VALUE_STRING_LITERAL: {
      instr.first.type = NOX_BC_OPERAND_STRING;
      instr.first.data.string.value = strdup(buffer);
    } break;

    case NOX_VALUE_NULL_LITERAL: {
      instr.first.type = NOX_BC_OPERAND_NULL;
      instr.first.data.null.value = NOX_BOOL_TRUE;
    } break;

    case NOX_VALUE_NONE: {
      instr.first.type = NOX_BC_OPERAND_NONE;
      instr.first.data.none.value = NOX_BOOL_TRUE;
    } break;
  }

  if (!NoxBCCompiler_emit(&instr, NULL)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "falha ao emitir instrução\n"
    );
    return NOX_BOOL_FALSE;
  }

  if (n->data.token->type == NOX_MINUS) {
    NoxObject_bytecode_instr op;
    op.first.type = NOX_BC_OPERAND_UNUSED;
    op.first.data.unused.unused = 0;

    op.second.type = NOX_BC_OPERAND_UNUSED;
    op.second.data.unused.unused = 0;

    op.opcode = NOX_BC_NEG;

    if (!NoxBCCompiler_emit(&op, NULL)) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "falha ao emitir instrução de operador\n"
      );
      return NOX_BOOL_FALSE;
    }
  }

  return NOX_BOOL_TRUE;
}

static inline Nox_BooleanType
  NoxBCCompiler_compile_identifier
  ( const NoxObject_AST_node* n,
    Nox_BooleanType read) {
  NOX_BCCOMPILER_EVALUATE(NOX_BOOL_FALSE);

  if (n == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node = NULL\n"
    );
    return NOX_BOOL_FALSE;
  }

  if (n->type != NOX_AST_IDENTIFIER) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node type != AST_IDENTIFIER\n"
    );
    return NOX_BOOL_FALSE;
  }

  if (n->data.token == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "token = NULL\n"
    );
    return NOX_BOOL_FALSE;
  }

  if (n->data.token->start == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "token start = NULL\n"
    );
    return NOX_BOOL_FALSE;
  }

  NoxObject_bytecode_instr instr;

  int size = snprintf(
    NULL, 0, 
    "%.*s",
    (int)n->data.token->length,
    n->data.token->start
  );

  char buffer[size + 1];
  snprintf(
    buffer,
    sizeof(buffer),
    "%.*s",
    (int)n->data.token->length,
    n->data.token->start
  );

  instr.second.type = NOX_BC_OPERAND_UNUSED;
  instr.second.data.unused.unused = 0;

  if (read) {
    instr.opcode = NOX_BC_LOAD;
    instr.first.type = NOX_BC_OPERAND_LOAD;

    instr.first.data.var_name.identifier = buffer;
  }
  else {
    instr.opcode = NOX_BC_STORE;
    instr.first.type = NOX_BC_OPERAND_STORE;

    instr.first.data.var_name.identifier = buffer;
  }

  if (!NoxBCCompiler_emit(&instr, NULL)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: push falhou\n"
    );
    return NOX_BOOL_FALSE;
  }

  return NOX_BOOL_TRUE;
}

/* Node Compilation */
static inline Nox_BooleanType
NoxBCCompiler_compile_node
( const NoxObject_AST_node* n,
  Nox_BooleanType read ) {
  NOX_BCCOMPILER_EVALUATE(NOX_BOOL_FALSE);

  if (n == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  switch(n->type) {
    case NOX_AST_LITERAL:
      return NoxBCCompiler_compile_literal(n);

    case NOX_AST_IDENTIFIER:
      return NoxBCCompiler_compile_identifier(n, read);

    case NOX_AST_BINARY:
      return NoxBCCompiler_compile_binary(n);

    default:
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "node type not recognised\n"
      );

      return NOX_BOOL_FALSE;
  }
}