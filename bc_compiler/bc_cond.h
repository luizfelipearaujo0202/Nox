#pragma once

#include "../structures/ast_structures.h"
#include "../structures/bc_structures.h"

#include "../aux_files/debug.h"

#include "bc_aux.h"
#include "bc_expr.h"
#include "bc_values.h"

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