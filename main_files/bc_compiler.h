#pragma once

#include "../structures/structures.h"
#include "../structures/bc_structures.h"

#include "../aux_files/dynamic_array.h"

#include "../aux_files/debug.h"

extern NoxObject_bc_context* NOX_BC_CTX;

#include "../bc_compiler/bc_aux.h"
#include "../bc_compiler/bc_lifetime.h"

#include "../bc_compiler/bc_values.h"
#include "../bc_compiler/bc_expr.h"
#include "../bc_compiler/bc_assign.h"
#include "../bc_compiler/bc_cond.h"


static inline Nox_BooleanType
NoxBCCompiler_compile(const NoxObject_AST_program* p) {
  NOX_BCCOMPILER_EVALUATE(NOX_BOOL_FALSE);

  if (p == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "program = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (p->statements == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "program->statements = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (!NoxDynaArr_is_valid(p->statements)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid program->statements\n"
    );

    return NOX_BOOL_FALSE;
  }

  for (size_t i = 0; i < p->statements->count; i++) {
    NoxObject_AST_node* node = *(NoxObject_AST_node**)
      NoxDynaArr_get(p->statements, i);

    if (node == NULL) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "statement %zu = NULL\n", i
      );

      return NOX_BOOL_FALSE;
    }

    Nox_BooleanType res = NOX_BOOL_FALSE;
    Nox_BooleanType fatal = NOX_BOOL_FALSE;

    switch (node->type) {
      case NOX_AST_LITERAL:
        res = NoxBCCompiler_compile_literal(node); 
        break;

      case NOX_AST_IDENTIFIER:
        res = NoxBCCompiler_compile_identifier(node, NOX_BC_ACCESS_READ); 
        break;

      case NOX_AST_UNARY:
        res = NoxBCCompiler_compile_unary(node);
        break;

      case NOX_AST_BINARY:
        res = NoxBCCompiler_compile_binary(node);
        break;

      case NOX_AST_ASSIGNMENT:
        res = NoxBCCompiler_compile_assignment(node);
        break;

      case NOX_AST_IF:
        res = NoxBCCompiler_compile_if_statement(node);
        break;

      case NOX_AST_FOR:
        res = NoxBCCompiler_compile_for_statement(node);
        break;

      case NOX_AST_WHILE:
        res = NoxBCCompiler_compile_while_statement(node);
        break;

      case NOX_AST_BREAK:
        res = NoxBCCompiler_compile_break(node);
        break;

      case NOX_AST_CONTINUE:
        res = NoxBCCompiler_compile_continue(node);
        break;

      default:
        NOX_BCCOMPILER_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "statement %zu - compilation of type %s not implemented\n",
          i, NoxDebug_show_ast_type(node)
        );

        fatal = NOX_BOOL_TRUE;
    }

    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_TRACE,
      "statement %zu: result: %s | fatal: %s\n",
      i, res ? "true" : "false", fatal ? "true" : "false"
    );

    if (!res) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "statement %zu - propagation: compilation returned false\n",
        i
      );

      fatal = NOX_BOOL_TRUE;
    }

    if (fatal)
      { return NOX_BOOL_FALSE; }
  }

  return NOX_BOOL_TRUE;
}