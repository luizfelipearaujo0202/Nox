#include "../aux_files/debug.h"

#include "../structures/ast_structures.h"
#include "../structures/bc_structures.h"

#include "bc_aux.h"
#include "bc_flow.h"
#include "bc_values.h"
#include "bc_expr.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "bc_assign.h"

extern NoxObject_bc_context* NOX_BC_CTX;

/*==================================
=======      ASSIGNMENT      =======
==================================*/

Nox_BooleanType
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


Nox_BooleanType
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


Nox_BooleanType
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



Nox_BooleanType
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

/*==================================
==================================*/



/*===================================
=======      CONDITIONAL      =======
===================================*/

Nox_BooleanType
NoxBCCompiler_compile_if_statement
(const NoxObject_AST_node* n) {
  NOX_BCCOMPILER_FUNC_INIT(
    NOX_BOOL_FALSE,
    n,
    NOX_AST_IF
  );

  NOX_BCCOMPILER_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "condition=%s | then_branch=%s | else_branch=%s\n",
    n->data.if_statement.condition == NULL
    ? "NULL" : "ok",
    n->data.if_statement.then_branch == NULL
    ? "NULL" : "ok",
    n->data.if_statement.else_branch == NULL
    ? "NULL" : "ok"
  );

  Nox_BooleanType fatal = NOX_BOOL_FALSE;

  if (n->data.if_statement.condition == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "condition = NULL\n"
    );

    fatal = NOX_BOOL_TRUE;
  }

  if (n->data.if_statement.then_branch == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "then_branch = NULL\n"
    );

    fatal = NOX_BOOL_TRUE;
  }
  else if (!NoxDynaArr_is_valid(
    n->data.if_statement.then_branch
  )) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid then branch\n"
    );

    fatal = NOX_BOOL_TRUE;
  }

  if (
    n->data.if_statement.else_branch != NULL &&
    !NoxDynaArr_is_valid(
    n->data.if_statement.else_branch
  )) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid else branch\n"
    );

    fatal = NOX_BOOL_TRUE;
  }

  if (fatal) 
    { return NOX_BOOL_FALSE; }


  if (!NoxBCCompiler_compile_condition(n->data.if_statement.condition)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "condition compilation returned false\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxObject_bc_instr jif; // Jump If False
  jif.opcode = NOX_BC_JUMP_IF_FALSE;

  jif.first.unused = NOX_BOOL_FALSE;
  jif.first.type = NOX_BC_OPERAND_JUMP;

  jif.second.unused = NOX_BOOL_TRUE;
  jif.second.type = NOX_BC_OPERAND_UNUSED;
  jif.second.data.unused = 0;

  size_t jif_handle; 
  if (!NoxBCCompiler_emit(&jif, &jif_handle)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "cannot emit jump if false instruction\n"
    );

    return NOX_BOOL_FALSE;
  }

  // Then branch
  if (!NoxBCCompiler_compile_statement_array
      (n->data.if_statement.then_branch)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: cannot compile then branch\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (n->data.if_statement.else_branch == NULL) { 
    // JIF index modify
    NoxObject_bc_instr* emitted_jif =
      NoxBCCompiler_instr_get(jif_handle);

    if (emitted_jif == NULL) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "emitted_jif = NULL\n"
      );

      return NOX_BOOL_FALSE;
    }

    emitted_jif->first.data.jump.index =
      NOX_BC_CTX->data->count;
    return NOX_BOOL_TRUE;
  }

  // Jump instruction if else exists
  NoxObject_bc_instr jmp;
  jmp.opcode = NOX_BC_JUMP;

  jmp.first.unused = NOX_BOOL_FALSE;
  jmp.first.type = NOX_BC_OPERAND_JUMP;

  jmp.second.unused = NOX_BOOL_TRUE;
  jmp.second.type = NOX_BC_OPERAND_UNUSED;
  jmp.second.data.unused = 0;

  size_t jmp_handle;
  if (!NoxBCCompiler_emit(&jmp, &jmp_handle)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "cannot emit jump instruction\n"
    );

    return NOX_BOOL_FALSE;
  }

  // JIF index modify to else start
  NoxObject_bc_instr* emitted_jif =
    NoxBCCompiler_instr_get(jif_handle);

  if (emitted_jif == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "emitted_jif = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  emitted_jif->first.data.jump.index =
    NOX_BC_CTX->data->count;

  // Else branch
  if (!NoxBCCompiler_compile_statement_array
      (n->data.if_statement.else_branch)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: cannot compile else branch\n"
    );

    return NOX_BOOL_FALSE;
  }

    // JMP index modify
  NoxObject_bc_instr* emitted_jmp =
    NoxBCCompiler_instr_get(jmp_handle);

  if (emitted_jmp == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "emitted_jmp = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  emitted_jmp->first.data.jump.index =
    NOX_BC_CTX->data->count;

  return NOX_BOOL_TRUE;
}



Nox_BooleanType
NoxBCCompiler_compile_while_statement
(const NoxObject_AST_node* n) {
  NOX_BCCOMPILER_FUNC_INIT(
    NOX_BOOL_FALSE,
    n, NOX_AST_WHILE
  );

  if (n->data.while_statement.condition == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "condition = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (n->data.while_statement.body == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "body = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }
  else if (
    !NoxDynaArr_is_valid(
      n->data.while_statement.body
    )
  ) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid body\n"
    );

    return NOX_BOOL_FALSE;
  }

  const size_t condition_start = NOX_BC_CTX->data->count;

  if (!NoxBCCompiler_loop_push(condition_start)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: cannot push loop context\n"
    );

    return NOX_BOOL_FALSE;
  }

  // Compilation
  if (!NoxBCCompiler_compile_condition(n->data.while_statement.condition)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: cannot compile condition\n"
    );

    NoxBCCompiler_loop_pop();
    return NOX_BOOL_FALSE;
  }

  NoxObject_bc_instr initial_jif;
  initial_jif.opcode = NOX_BC_JUMP_IF_FALSE;

  initial_jif.first.unused = NOX_BOOL_FALSE;
  initial_jif.first.type = NOX_BC_OPERAND_JUMP;

  initial_jif.second.unused = NOX_BOOL_TRUE;
  initial_jif.second.type = NOX_BC_OPERAND_UNUSED;
  initial_jif.second.data.unused = 0;

  size_t initial_jif_handle;
  if (!NoxBCCompiler_emit(&initial_jif, &initial_jif_handle)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "cannot emit initial jump if false instruction\n"
    );

    NoxBCCompiler_loop_pop();
    return NOX_BOOL_FALSE;
  }

  if (!NoxBCCompiler_loop_handle_push(&initial_jif_handle)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: failed to push initial jump if false handle\n"
    );

    NoxBCCompiler_loop_pop();
    return NOX_BOOL_FALSE;
  }

  for (size_t i = 0; i < n->data.while_statement.body->count; i++) {
    NoxObject_AST_node* node = *(NoxObject_AST_node**)
      NoxDynaArr_get(n->data.while_statement.body, i);

    if (node == NULL) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "node %zu = NULL\n", i
      );

      NoxBCCompiler_loop_pop();
      return NOX_BOOL_FALSE;
    }

    if (!NoxBCCompiler_compile_node(node, NOX_BC_ACCESS_READ)) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "node %zu compilation failed\n",
        i
      );

      NoxBCCompiler_loop_pop();
      return NOX_BOOL_FALSE;
    }
  }

  NoxObject_bc_instr jmp;

  jmp.opcode = NOX_BC_JUMP;

  jmp.first.type = NOX_BC_OPERAND_JUMP;
  jmp.first.unused = NOX_BOOL_FALSE;
  jmp.first.data.jump.index = condition_start;

  jmp.second.unused = NOX_BOOL_TRUE;
  jmp.second.type = NOX_BC_OPERAND_UNUSED;
  jmp.second.data.unused = 0;

  if (!NoxBCCompiler_emit(&jmp, NULL)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "cannot emit final jump instruction\n"
    );

    NoxBCCompiler_loop_pop();
    return NOX_BOOL_FALSE;
  }

  size_t final_index = NOX_BC_CTX->data->count;
  if (!NoxBCCompiler_loop_patch_handles(final_index)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: cannot patch handles\n"
    );

    NoxBCCompiler_loop_pop();
    return NOX_BOOL_FALSE;
  }

  NoxBCCompiler_loop_pop();
  return NOX_BOOL_TRUE;
}

/*==================================
==================================*/