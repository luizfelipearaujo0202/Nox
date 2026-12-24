#pragma once

#include "../structures/structures.h"
#include "../structures/ast_structures.h"
#include "../structures/bc_structures.h"

#include "../aux_files/debug.h"

#include "bc_aux.h"
#include "bc_cond.h"
#include "bc_loop_control.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static inline Nox_BooleanType
NoxBCCompiler_compile_binary(const NoxObject_AST_node* n);

static inline Nox_BooleanType
NoxBCCompiler_compile_unary(const NoxObject_AST_node* n);

static inline Nox_BooleanType
NoxBCCompiler_compile_assignment(const NoxObject_AST_node* n);

static inline Nox_BooleanType
NoxBCCompiler_compile_if_statement(const NoxObject_AST_node* n);

static inline Nox_BooleanType
  NoxBCCompiler_compile_literal
  (const NoxObject_AST_node* n) {
  NOX_BCCOMPILER_FUNC_INIT(
    NOX_BOOL_FALSE,
    n, NOX_AST_LITERAL
  );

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

  NoxObject_bc_instr instr;
  memset(&instr, 0, sizeof(instr));

  instr.opcode = NOX_BC_PUSH;

  instr.first.unused = NOX_BOOL_FALSE;

  instr.second.unused = NOX_BOOL_TRUE;
  instr.second.type = NOX_BC_OPERAND_UNUSED;
  instr.second.data.unused = 0;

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
      instr.first.data.boolean.value = NOX_BOOL_FALSE;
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
      instr.first.data.string.value = buffer;
    } break;

    case NOX_VALUE_NULL_LITERAL: {
      instr.first.type = NOX_BC_OPERAND_NULL;
      instr.first.data.null.value = NOX_BOOL_TRUE;
    } break;

    case NOX_VALUE_NONE: {
      instr.first.type = NOX_BC_OPERAND_NONE;
      instr.first.data.none.value = NOX_BOOL_TRUE;
    } break;

    default:
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "literal type not recognised\n"
      );
      return NOX_BOOL_FALSE;
  }

  if (!NoxBCCompiler_emit(&instr, NULL)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to emit instruction\n"
    );
    return NOX_BOOL_FALSE;
  }

  if (n->data.token->type == NOX_MINUS) {
    NoxObject_bc_instr op;
    memset(&op, 0, sizeof(op));

    op.first.unused = NOX_BOOL_TRUE;
    op.first.type = NOX_BC_OPERAND_UNUSED;
    op.first.data.unused = 0;

    op.second.unused = NOX_BOOL_TRUE;
    op.second.type = NOX_BC_OPERAND_UNUSED;
    op.second.data.unused = 0;

    op.opcode = NOX_BC_NEG;

    if (!NoxBCCompiler_emit(&op, NULL)) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "failed to emit operator instruction\n"
      );
      return NOX_BOOL_FALSE;
    }
  }

  return NOX_BOOL_TRUE;
}

static inline Nox_BooleanType
  NoxBCCompiler_compile_identifier
  ( const NoxObject_AST_node* n,
    Nox_BCAccess access) {
  NOX_BCCOMPILER_FUNC_INIT(
    NOX_BOOL_FALSE,
    n, NOX_AST_IDENTIFIER
  );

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

  int size = snprintf(
    NULL, 0, 
    "%.*s",
    (int)n->data.token->length,
    n->data.token->start
  ) + 1;

  char* buffer = (char*)NOX_MEM_ALLOC(size);
  if (buffer == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "buffer allocation failed\n"
    );

    return NOX_BOOL_FALSE;
  }

  snprintf(
    buffer,
    size,
    "%.*s",
    (int)n->data.token->length,
    n->data.token->start
  );

  NoxObject_bc_instr instr;
  memset(&instr, 0, sizeof(instr));

  instr.first.unused = NOX_BOOL_FALSE;
  instr.first.type = NOX_BC_OPERAND_IDENTIFIER;
  instr.first.data.identifier = buffer;

  instr.second.unused = NOX_BOOL_TRUE;
  instr.second.type = NOX_BC_OPERAND_UNUSED;
  instr.second.data.unused = 0;

  Nox_BooleanType r = NOX_BOOL_TRUE;

  switch (access) {
    case NOX_BC_ACCESS_READ: {
      instr.opcode = NOX_BC_LOAD;
    } break;
    
    case NOX_BC_ACCESS_WRITE: {
      instr.opcode = NOX_BC_STORE;
    } break;

    default:
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "access not recognised: %s",
        NoxDebug_bc_access(access)
      );

      r = NOX_BOOL_FALSE;
  }

  if (r && !NoxBCCompiler_emit(&instr, NULL)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to emit instruction\n"
    );
    r = NOX_BOOL_FALSE;
  }

  NOX_MEM_FREE(buffer);

  return r;
}

/* Node Compilation */
static inline Nox_BooleanType
NoxBCCompiler_compile_node
( const NoxObject_AST_node* n,
  Nox_BCAccess access ) {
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
      return NoxBCCompiler_compile_identifier(n, access);

    case NOX_AST_UNARY:
      return NoxBCCompiler_compile_unary(n);

    case NOX_AST_BINARY:
      return NoxBCCompiler_compile_binary(n);

    case NOX_AST_ASSIGNMENT:
      return NoxBCCompiler_compile_assignment(n);

    case NOX_AST_IF:
      return NoxBCCompiler_compile_if_statement(n);

    case NOX_AST_WHILE:
      return NoxBCCompiler_compile_while_statement(n);

    case NOX_AST_BREAK:
      return NoxBCCompiler_compile_break(n);

    case NOX_AST_CONTINUE:
      return NoxBCCompiler_compile_continue(n);

    default:
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "node type not recognised\n"
      );

      return NOX_BOOL_FALSE;
  }
}