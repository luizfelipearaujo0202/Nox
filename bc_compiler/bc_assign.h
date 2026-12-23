#pragma once

#include "../aux_files/debug.h"

#include "../structures/ast_structures.h"
#include "../structures/bc_structures.h"

#include "bc_aux.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static inline Nox_BooleanType
NoxBCCompiler_compile_node(const NoxObject_AST_node* n, Nox_BCAccess access);

static inline Nox_BooleanType
NoxBCCompiler_compile_const_instr
(const NoxObject_AST_node* n) {
  NOX_BCCOMPILER_FUNC_INIT(
    NOX_BOOL_FALSE, n, 
    NOX_AST_ASSIGNMENT
  );

  if (n->data.assignment.identifier->data.token == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "identifier token = NULL\n"
    );
    return NOX_BOOL_FALSE;
  }

  if (n->data.assignment.identifier->data.token->start == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "identifier token start = NULL\n"
    );
    return NOX_BOOL_FALSE;
  }

  if (!n->data.assignment.is_constant)
    { return NOX_BOOL_FALSE; }

  int size = n->data.assignment.identifier->data.token->length + 1;

  // Constant instruction compilation
  NOX_BCCOMPILER_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "compilating constant instruction\n"
  );

  char* const_buffer = (char*)NOX_MEM_ALLOC(size);
  if (const_buffer == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "constant buffer allocation failed\n"
    );

    return NOX_BOOL_FALSE;
  }

  snprintf(
    const_buffer,
    size,
    "%.*s",
    (int)n->data.assignment.identifier->data.token->length,
    n->data.assignment.identifier->data.token->start
  );

  NoxObject_bc_instr const_instr;
  const_instr.opcode = NOX_BC_CONST;

  const_instr.first.unused = NOX_BOOL_FALSE;
  const_instr.first.type = NOX_BC_OPERAND_IDENTIFIER;
  const_instr.first.data.identifier = const_buffer;

  const_instr.second.unused = NOX_BOOL_TRUE;
  const_instr.second.type = NOX_BC_OPERAND_UNUSED;
  const_instr.second.data.unused = 0;

  if (!NoxBCCompiler_emit(&const_instr, NULL)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to emit constant instruction\n"
    );

    NOX_MEM_FREE(const_buffer);
    return NOX_BOOL_FALSE;
  }

  NOX_MEM_FREE(const_buffer);

  return NOX_BOOL_TRUE;
}


static inline Nox_BooleanType
NoxBCCompiler_compile_expl_instr
(const NoxObject_AST_node* n) {
  NOX_BCCOMPILER_FUNC_INIT(
    NOX_BOOL_FALSE, n, 
    NOX_AST_ASSIGNMENT
  );

  if (n->data.assignment.identifier->data.token == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "identifier token = NULL\n"
    );
    return NOX_BOOL_FALSE;
  }

  if (n->data.assignment.identifier->data.token->start == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "identifier token start = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  int size = n->data.assignment.identifier->data.token->length + 1;

  char* expl_buffer = (char*)NOX_MEM_ALLOC(size);
  if (expl_buffer == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "explicit type buffer allocation failed\n"
    );

    return NOX_BOOL_FALSE;
  }

  snprintf(
    expl_buffer,
    size,
    "%.*s",
    (int)n->data.assignment.identifier->data.token->length,
    n->data.assignment.identifier->data.token->start
  );

  NoxObject_bc_instr expl;
  memset(&expl, 0, sizeof(expl));
  expl.opcode = NOX_BC_EXPL_T;

  expl.first.unused = NOX_BOOL_FALSE;
  expl.first.type = NOX_BC_OPERAND_IDENTIFIER;
  expl.first.data.explicit_t.identifier = expl_buffer;
  expl.first.data.explicit_t.declared_type =
    n->data.assignment.type;

  expl.second.unused = NOX_BOOL_TRUE;
  expl.second.type = NOX_BC_OPERAND_UNUSED;
  expl.second.data.unused = 0;

  if (!NoxBCCompiler_emit(&expl, NULL)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to emit explicit type instruction\n"
    );

    NOX_MEM_FREE(expl_buffer);
    return NOX_BOOL_FALSE;
  }

  NOX_MEM_FREE(expl_buffer);
  return NOX_BOOL_TRUE;
}

static inline Nox_BooleanType
NoxBCCompiler_compile_node
( const NoxObject_AST_node* n,
  Nox_BCAccess access );

static inline Nox_BooleanType
NoxBCCompiler_compile_declaration
(const NoxObject_AST_node* n) {
  NOX_BCCOMPILER_FUNC_INIT(
    NOX_BOOL_FALSE, n, 
    NOX_AST_ASSIGNMENT
  );

  if (n->data.assignment.identifier == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node identifier = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (!n->data.assignment.explicit_type) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "declaration without explicit type\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (n->data.assignment.identifier->data.token == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "identifier token = NULL\n"
    );
    return NOX_BOOL_FALSE;
  }

  if (n->data.assignment.identifier->data.token->start == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "identifier token start = NULL\n"
    );
    return NOX_BOOL_FALSE;
  }

  int size = snprintf(
    NULL, 0, 
    "%.*s",
    (int)n->data.assignment.identifier->data.token->length,
    n->data.assignment.identifier->data.token->start
  ) + 1;

  char* decl_buffer = (char*)NOX_MEM_ALLOC(size);
  if (decl_buffer == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "declaration buffer allocation failed\n"
    );

    return NOX_BOOL_FALSE;
  }

  snprintf(
    decl_buffer,
    size,
    "%.*s",
    (int)n->data.assignment.identifier->data.token->length,
    n->data.assignment.identifier->data.token->start
  );

  NoxObject_bc_instr decl;
  memset(&decl, 0, sizeof(decl));
  decl.opcode = NOX_BC_DECL;

  decl.first.unused = NOX_BOOL_FALSE;
  decl.first.type = NOX_BC_OPERAND_NONE;
  decl.first.data.identifier = decl_buffer;

  decl.second.unused = NOX_BOOL_TRUE;
  decl.second.type = NOX_BC_OPERAND_UNUSED;
  decl.second.data.unused = 0;

  if (!NoxBCCompiler_emit(&decl, NULL)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to emit declaration instruction\n"
    );

    NOX_MEM_FREE(decl_buffer);
    return NOX_BOOL_FALSE;
  }

  if (!NoxBCCompiler_compile_expl_instr(n)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: failed to compile explicit type instruction\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxObject_bc_symbol symbol;
  memset(
    &symbol,
    0,
    sizeof(symbol)
  );

  symbol.identifier = decl_buffer;
  symbol.value = n->data.assignment.type;

  symbol.is_initialized = NOX_BOOL_FALSE;
  symbol.is_constant = n->data.assignment.is_constant;

  NOX_BCCOMPILER_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "symbol: identifier=%s | value=%s | is_init=false | is_const=%s\n",
    decl_buffer,
    NoxDebug_value_type_name(symbol.value),
    symbol.is_constant ? "true" : "false"
  );

  if (!NoxBCCompiler_symbol_push(&symbol)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "cannot push symbol\n"
    );

    NOX_MEM_FREE(decl_buffer);
    return NOX_BOOL_FALSE;
  }

  NOX_MEM_FREE(decl_buffer);

  if (n->data.assignment.is_constant &&
      !NoxBCCompiler_compile_const_instr(n)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: failed to compile constant instruction\n"
    );

    return NOX_BOOL_FALSE;
  }

  return NOX_BOOL_TRUE;
}



static inline Nox_BooleanType
NoxBCCompiler_compile_assignment
(const NoxObject_AST_node* n) {
  NOX_BCCOMPILER_FUNC_INIT(
    NOX_BOOL_FALSE,
    n, NOX_AST_ASSIGNMENT
  );

  /* Only declaration; don't have initial value */
  if (n->data.assignment.is_declaration) 
    { return NoxBCCompiler_compile_declaration(n); }

  /* Value compilation */
  if (n->data.assignment.value == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "value node = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (!NoxBCCompiler_compile_node(
      n->data.assignment.value,
      NOX_BC_ACCESS_READ
    )) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "cannot compile value\n"
    );

    return NOX_BOOL_FALSE;
  }

  /* Identifier compilation */
  if (n->data.assignment.identifier == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "identifier node = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (!NoxBCCompiler_compile_node(
    n->data.assignment.identifier,
    NOX_BC_ACCESS_WRITE
  )) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "cannot compile identifier\n"
    );

    return NOX_BOOL_FALSE;
  }
  
  int size = n->data.assignment.identifier->data.token->length + 1;

  char buffer[size];
  snprintf(
    buffer,
    size,
    "%.*s",
    size - 1,
    n->data.assignment.identifier->data.token->start
  );

  NoxObject_bc_symbol symbol;
  symbol.identifier = buffer;
  symbol.value = n->data.assignment.type;

  symbol.is_initialized = NOX_BOOL_TRUE;
  symbol.is_constant = n->data.assignment.is_constant;

  NOX_BCCOMPILER_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "symbol: identifier=%s | value=%s | is_init=true | is_const=%s\n",
    buffer,
    NoxDebug_value_type_name(symbol.value),
    symbol.is_constant ? "true" : "false"
  );

  if (!NoxBCCompiler_symbol_push(&symbol)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "cannot push symbol\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (n->data.assignment.explicit_type &&
      !NoxBCCompiler_compile_expl_instr(n)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: failed to compile explicit type instruction\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (n->data.assignment.is_constant &&
      !NoxBCCompiler_compile_const_instr(n)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: failed to compile constant instruction\n"
    );

    return NOX_BOOL_FALSE;
  }

  return NOX_BOOL_TRUE;
}