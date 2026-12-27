#pragma once

#include "../structures/structures.h"
#include "../structures/ast_structures.h"
#include "../structures/bc_structures.h"

#include "../aux_files/debug.h"

#include "bc_aux.h"
#include "bc_flow.h"

#include <stddef.h>
#include <stdio.h>

static inline Nox_BooleanType
NoxBCCompiler_compile_node(const NoxObject_AST_node* n, Nox_BCAccess access);

static inline Nox_BooleanType
NoxBCCompiler_compile_literal(const NoxObject_AST_node* n);

static inline Nox_BooleanType
NoxBCCompiler_compile_identifier(const NoxObject_AST_node* n, Nox_BCAccess access);

static inline Nox_BooleanType
NoxBCCompiler_compile_binary
(const NoxObject_AST_node* n) {
  NOX_BCCOMPILER_FUNC_INIT(
    NOX_BOOL_FALSE,
    n, NOX_AST_BINARY
  );

  if (n->data.binary.left == NULL ||
      n->data.binary.right == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "%s node = NULL\n",
      n->data.binary.left == NULL &&
      n->data.binary.right == NULL
      ? "left & right"
      : n->data.binary.left == NULL
        ? "left" : "right"
    );

    return NOX_BOOL_FALSE;
  }

  Nox_BCAccess read = NOX_BC_ACCESS_READ;

  NoxObject_AST_node* left = n->data.binary.left;
  NoxObject_AST_node* right = n->data.binary.right;

  Nox_BooleanType left_ok = NoxBCCompiler_compile_node(left, read);

  // Short-circuit
  if (n->data.binary.op == NOX_AST_OP_AND ||
      n->data.binary.op == NOX_AST_OP_OR) {
    if (!NoxBCCompiler_jump_push(NOX_BC_CTX->data->count)) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "propagation: cannot push jump context\n"
      );

      return NOX_BOOL_FALSE;
    }
  }

  if (n->data.binary.op == NOX_AST_OP_AND) {
    NoxObject_bc_instr i;
    i.opcode = NOX_BC_JUMP_IF_FALSE;

    i.first.unused = NOX_BOOL_FALSE;
    i.first.type = NOX_BC_OPERAND_JUMP;
    i.first.data.jump.index = 0;

    i.second.unused = NOX_BOOL_TRUE;
    i.second.type = NOX_BC_OPERAND_UNUSED;
    i.first.data.unused = 0;

    size_t instr_handle;

    if (!NoxBCCompiler_emit(&i, &instr_handle)) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "failed to emit short-circuit AND jump\n"
      );
      return NOX_BOOL_FALSE;
    }

    NoxObject_bc_jump jif;
    jif.handle = instr_handle;
    jif.type = NOX_BC_JUMP_COND;

    if (!NoxBCCompiler_jump_handle_push(&jif)) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "failed to push short-circuit AND jump handle\n"
      );
      return NOX_BOOL_FALSE;
    }
  }

  else if (n->data.binary.op == NOX_AST_OP_OR) {
    NoxObject_bc_instr i;
    i.opcode = NOX_BC_JUMP_IF_TRUE;

    i.first.unused = NOX_BOOL_FALSE;
    i.first.type = NOX_BC_OPERAND_JUMP;
    i.first.data.jump.index = 0;

    i.second.unused = NOX_BOOL_TRUE;
    i.second.type = NOX_BC_OPERAND_UNUSED;
    i.first.data.unused = 0;

    size_t instr_handle;

    if (!NoxBCCompiler_emit(&i, &instr_handle)) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "failed to emit short-circuit OR jump\n"
      );
      return NOX_BOOL_FALSE;
    }

    NoxObject_bc_jump jit;
    jit.handle = instr_handle;
    jit.type = NOX_BC_JUMP_COND;

    if (!NoxBCCompiler_jump_handle_push(&jit)) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "failed to push short-circuit OR jump handle\n"
      );
      return NOX_BOOL_FALSE;
    }
  }

  Nox_BooleanType right_ok = NoxBCCompiler_compile_node(right, read);

  if (!left_ok || !right_ok) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "%s compilation = false\n",
      !left_ok && !right_ok
      ? "left & right"
      : !left_ok
        ? "left" : "right"
    );

    return NOX_BOOL_FALSE;
  }

  NoxObject_bc_instr op;

  op.first.unused = NOX_BOOL_TRUE;
  op.first.type = NOX_BC_OPERAND_UNUSED;
  op.first.data.unused = 0;

  op.second.unused = NOX_BOOL_TRUE;
  op.second.type = NOX_BC_OPERAND_UNUSED;
  op.second.data.unused = 0;

  switch(n->data.binary.op) {
    case NOX_AST_OP_PLUS:
      op.opcode = NOX_BC_ADD;
      break;

    case NOX_AST_OP_MINUS:
      op.opcode = NOX_BC_SUB;
      break;

    case NOX_AST_OP_MULTIPLY:
      op.opcode = NOX_BC_MUL;
      break;

    case NOX_AST_OP_DIVIDE:
      op.opcode = NOX_BC_DIV;
      break;

    case NOX_AST_OP_MODULE:
      op.opcode = NOX_BC_MOD;
      break;

    case NOX_AST_OP_EQUAL:
      op.opcode = NOX_BC_EQ;
      break;

    case NOX_AST_OP_NOT_EQUAL:
      op.opcode = NOX_BC_NEQ;
      break;

    case NOX_AST_OP_GREATER:
      op.opcode = NOX_BC_GT;
      break;

    case NOX_AST_OP_GREATER_EQUAL:
      op.opcode = NOX_BC_GTE;
      break;

    case NOX_AST_OP_LESS:
      op.opcode = NOX_BC_LT;
      break;

    case NOX_AST_OP_LESS_EQUAL:
      op.opcode = NOX_BC_LTE;
      break;

    case NOX_AST_OP_AND:
    case NOX_AST_OP_OR:
      op.opcode = NOX_BC_JUMP;
      break;

    default: {
      int size = 0;
      if (n->data.binary.op_token != NULL) {
        size = snprintf(
          NULL, 0,
          ": %.*s",
          (int)n->data.binary.op_token->length,
          n->data.binary.op_token->start
        );
      }

      char buffer[size];
      if (n->data.binary.op_token != NULL) {
        snprintf(
          buffer,
          sizeof(buffer),
          "%.*s",
          (int)n->data.binary.op_token->length,
          n->data.binary.op_token->start
        );
      }

      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "operador não reconhecido em binary: %s\n",
        size == 0 ? "" : buffer
      );

      return NOX_BOOL_FALSE;
    }
  }

  if (op.opcode == NOX_BC_JUMP) {
    op.first.data.jump.index = NOX_BC_CTX->data->count + 2;
    op.first.type = NOX_BC_OPERAND_JUMP;
    op.first.unused = NOX_BOOL_FALSE;
  }

  if (!NoxBCCompiler_emit(&op, NULL)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to emit operator\n"
    );
    return NOX_BOOL_FALSE;
  }

  if ((n->data.binary.op == NOX_AST_OP_AND ||
      n->data.binary.op == NOX_AST_OP_OR)) {
    if (NOX_BC_CTX->jump_stack->count > 0) {
      if (!NoxBCCompiler_jump_patch_handles(
        NOX_BC_CTX->data->count, NOX_BC_JUMP_COND
      )) {
        NOX_BCCOMPILER_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "failed to patch jump handles\n"
        );
        return NOX_BOOL_FALSE;
      }

      NoxBCCompiler_jump_pop();
    }

    NoxObject_bc_instr p;
    p.opcode = NOX_BC_PUSH;

    p.first.unused = NOX_BOOL_FALSE;
    p.first.type = NOX_BC_OPERAND_BOOL;
    p.first.data.boolean.value =
      n->data.binary.op == NOX_AST_OP_AND
      ? NOX_BOOL_FALSE
      : NOX_BOOL_TRUE;

    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_INFO,
      "logical res value=%s\n",
      p.first.data.boolean.value ? "true" : "false"
    );

    p.second.unused = NOX_BOOL_TRUE;
    p.second.type = NOX_BC_OPERAND_UNUSED;
    p.second.data.unused = 0;

    if (!NoxBCCompiler_emit(&p, NULL)) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "failed to emit logical result\n"
      );
      return NOX_BOOL_FALSE;
    }
  }

  return NOX_BOOL_TRUE;
}



static inline Nox_BooleanType
NoxBCCompiler_compile_unary
(const NoxObject_AST_node* n) {
  NOX_BCCOMPILER_FUNC_INIT(
    NOX_BOOL_FALSE,
    n, NOX_AST_UNARY
  );

  if (!NoxBCCompiler_compile_node(n->data.unary.operation, NOX_BC_ACCESS_READ)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "operation compilation = false\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxObject_bc_instr op;
  memset(&op, 0, sizeof(op));

  op.first.unused = NOX_BOOL_TRUE;
  op.first.type = NOX_BC_OPERAND_UNUSED;
  op.first.data.unused = 0;

  op.second.unused = NOX_BOOL_TRUE;
  op.second.type = NOX_BC_OPERAND_UNUSED;
  op.second.data.unused = 0;

  switch (n->data.unary.operand) {
    case NOX_AST_OP_NOT:
      op.opcode = NOX_BC_NOT;
      break;

    case NOX_AST_OP_MINUS:
      /* Operand is minus when parser 
      identificates a identifier before it */
      op.opcode = NOX_BC_NEG;
      break;

    default: {
      int size = 1;
      if (n->data.unary.token != NULL) {
        size = snprintf(
          NULL, 0,
          ": %.*s",
          (int)n->data.unary.token->length,
          n->data.unary.token->start
        );
      }

      char buffer[size];
      if (n->data.unary.token != NULL) {
        snprintf(
          buffer,
          sizeof(buffer),
          ": %.*s",
          (int)n->data.unary.token->length,
          n->data.unary.token->start
        );
      }

      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "operador não reconhecido em unary%s\n",
        size == 1 ? "" : buffer
      );

      return NOX_BOOL_FALSE;
    }
  }

  if (!NoxBCCompiler_emit(&op, NULL)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "falha ao emitir operador\n"
    );
    return NOX_BOOL_FALSE;
  }

  return NOX_BOOL_TRUE;
}


static inline Nox_BooleanType
NoxBCCompiler_compile_statement_array
(const NoxObject_dynamic_array* a) {
  NOX_BCCOMPILER_EVALUATE(NOX_BOOL_FALSE);

  if (a == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "array = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (!NoxDynaArr_is_valid(a)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid array\n"
    );

    return NOX_BOOL_FALSE;
  }

  for (size_t i = 0; i < a->count; i++) {
    const NoxObject_AST_node* node = 
      *(const NoxObject_AST_node**)
      NoxDynaArr_get(a, i);

    if (node == NULL) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "node %zu = NULL\n", i
      );

      return NOX_BOOL_FALSE;
    }

    if (!NoxBCCompiler_compile_node(node, NOX_BC_ACCESS_READ)) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "cannot compile node %zu\n", i
      );

      return NOX_BOOL_FALSE;
    }
  }
  return NOX_BOOL_TRUE;
}


static inline Nox_BooleanType
NoxBCCompiler_compile_condition
(const NoxObject_AST_node* n) {
  NOX_BCCOMPILER_EVALUATE(NOX_BOOL_FALSE);

  if (n == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node = NULL\n"
    );
    return NOX_BOOL_FALSE;
  }

  switch (n->type) {
    case NOX_AST_LITERAL:
      return NoxBCCompiler_compile_literal(n);

    case NOX_AST_IDENTIFIER:
      return NoxBCCompiler_compile_identifier(n, NOX_BC_ACCESS_READ);

    case NOX_AST_UNARY:
      return NoxBCCompiler_compile_unary(n);

    case NOX_AST_BINARY:
      return NoxBCCompiler_compile_binary(n);

    default: {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "unsupported node type %s\n",
        NoxDebug_show_ast_type(n)
      );
      return NOX_BOOL_FALSE;
    }
  }
}