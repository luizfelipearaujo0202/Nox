#pragma once

#include "../structures/ast_structures.h"
#include "../structures/bc_structures.h"

#include "../aux_files/debug.h"
#include "../aux_files/dynamic_array.h"

#include "bc_aux.h"

static inline Nox_BooleanType
NoxBCCompiler_compile_node(const NoxObject_AST_node* n, Nox_BCAccess access);

static inline Nox_BooleanType
NoxBCCompiler_compile_condition(const NoxObject_AST_node* n);

static inline Nox_BooleanType
NoxBCCompiler_compile_statement_array(const NoxObject_dynamic_array* a);

static inline Nox_BooleanType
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