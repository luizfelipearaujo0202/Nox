#include "../aux_files/debug.h"

#include "../structures/ast_structures.h"
#include "../structures/bc_structures.h"

#include "bc_aux.h"
#include "bc_flow.h"
#include "bc_values.h"
#include "bc_expr.h"

#include <stddef.h>

extern NoxObject_bc_context* NOX_BC_CTX;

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

  NoxObject_bc_instr jif_instr; // Jump If False
  jif_instr.opcode = NOX_BC_JUMP_IF_FALSE;

  jif_instr.first.unused = NOX_BOOL_FALSE;
  jif_instr.first.type = NOX_BC_OPERAND_JUMP;

  jif_instr.second.unused = NOX_BOOL_TRUE;
  jif_instr.second.type = NOX_BC_OPERAND_UNUSED;
  jif_instr.second.data.unused = 0;

  size_t jif_handle; 
  if (!NoxBCCompiler_emit(&jif_instr, &jif_handle)) {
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
NoxBCCompiler_compile_for_statement
(const NoxObject_AST_node* n) {
  NOX_BCCOMPILER_FUNC_INIT(
    NOX_BOOL_FALSE,
    n,
    NOX_AST_FOR
  );

  /* init, condition and increment can be NULL */

  NOX_BCCOMPILER_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "body=%s\n",
    n->data.for_statement.body != NULL && 
      NoxDynaArr_is_valid(n->data.for_statement.body)
      ? "valid" : "invalid"
  );

  if (n->data.for_statement.body == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "body = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (!NoxDynaArr_is_valid(n->data.for_statement.body)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid body\n"
    );

    return NOX_BOOL_FALSE;
  }

  // Init compilation
  if (n->data.for_statement.init != NULL &&
      !NoxBCCompiler_compile_node(
        n->data.for_statement.init,
        NOX_BC_ACCESS_WRITE
      )) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: cannot compile 'for' init\n"
    );

    return NOX_BOOL_FALSE;
  }

  // Jump scope push
  const size_t condition_start = NOX_BC_CTX->data->count;

  if (!NoxBCCompiler_jump_push(condition_start)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: cannot push jump context\n"
    );

    return NOX_BOOL_FALSE;
  }

  // Condition compilation
  if (n->data.for_statement.condition != NULL) {

    if (!NoxBCCompiler_compile_condition
        (n->data.for_statement.condition)
    ) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "propagation: cannot compile 'for' condition\n"
      );

      NoxBCCompiler_jump_pop();
      return NOX_BOOL_FALSE;
    }

    NoxObject_bc_instr jif_instr;
    jif_instr.opcode = NOX_BC_JUMP_IF_FALSE;

    jif_instr.first.unused = NOX_BOOL_FALSE;
    jif_instr.first.type = NOX_BC_OPERAND_JUMP;
    jif_instr.first.data.jump.index = 0;

    jif_instr.second.unused = NOX_BOOL_TRUE;
    jif_instr.second.type = NOX_BC_OPERAND_UNUSED;
    jif_instr.second.data.unused = 0;

    size_t jif_handle;
    if (!NoxBCCompiler_emit(&jif_instr, &jif_handle)) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "cannot emit condition jump if false instruction\n"
      );

      NoxBCCompiler_jump_pop();
      return NOX_BOOL_FALSE;
    }

    NoxObject_bc_jump jif_jmp;
    jif_jmp.handle = jif_handle;
    jif_jmp.type = NOX_BC_JUMP_COND;

    if (!NoxBCCompiler_jump_handle_push(&jif_jmp)) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "propagation: failed to push condition jump if false handle\n"
      );

      NoxBCCompiler_jump_pop();
      return NOX_BOOL_FALSE;
    }
  }

  // Body compilation
  for (size_t i = 0; i < n->data.for_statement.body->count; i++) {
    NoxObject_AST_node* node = *(NoxObject_AST_node**)
      NoxDynaArr_get(n->data.for_statement.body, i);

    if (node == NULL) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "node %zu = NULL\n", i
      );

      NoxBCCompiler_jump_pop();
      return NOX_BOOL_FALSE;
    }

    if (!NoxBCCompiler_compile_node(node, NOX_BC_ACCESS_READ)) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "node %zu compilation failed\n",
        i
      );

      NoxBCCompiler_jump_pop();
      return NOX_BOOL_FALSE;
    }
  }

  // Continue instruction correction
  if (!NoxBCCompiler_jump_patch_handles(
      NOX_BC_CTX->data->count, NOX_BC_JUMP_CONTINUE
    )) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: failed to patch continue handles\n"
    );

    NoxBCCompiler_jump_pop();
    return NOX_BOOL_FALSE;
  }

  // Increment compilation
  if (n->data.for_statement.increment != NULL &&
      !NoxBCCompiler_compile_node(
        n->data.for_statement.increment,
        NOX_BC_ACCESS_WRITE
      )) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: cannot compile 'for' increment\n"
    );

    NoxBCCompiler_jump_pop();
    return NOX_BOOL_FALSE;
  }

  // Final jump to condition start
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

    NoxBCCompiler_jump_pop();
    return NOX_BOOL_FALSE;
  }

  size_t final_index = NOX_BC_CTX->data->count;
  if (!NoxBCCompiler_jump_patch_handles(
      final_index, NOX_BC_JUMP_BREAK | NOX_BC_JUMP_COND
    )) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: cannot patch handles\n"
    );

    NoxBCCompiler_jump_pop();
    return NOX_BOOL_FALSE;
  }

  NoxBCCompiler_jump_pop();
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

  if (!NoxBCCompiler_jump_push(condition_start)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: cannot push jump context\n"
    );

    return NOX_BOOL_FALSE;
  }

  // Compilation
  if (!NoxBCCompiler_compile_condition(n->data.while_statement.condition)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: cannot compile condition\n"
    );

    NoxBCCompiler_jump_pop();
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

    NoxBCCompiler_jump_pop();
    return NOX_BOOL_FALSE;
  }

  NoxObject_bc_jump initial_jif_jmp;
  initial_jif_jmp.handle = initial_jif_handle;
  initial_jif_jmp.type = NOX_BC_JUMP_COND;

  if (!NoxBCCompiler_jump_handle_push(&initial_jif_jmp)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: failed to push initial jump if false handle\n"
    );

    NoxBCCompiler_jump_pop();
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

      NoxBCCompiler_jump_pop();
      return NOX_BOOL_FALSE;
    }

    if (!NoxBCCompiler_compile_node(node, NOX_BC_ACCESS_READ)) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "node %zu compilation failed\n",
        i
      );

      NoxBCCompiler_jump_pop();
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

    NoxBCCompiler_jump_pop();
    return NOX_BOOL_FALSE;
  }

  size_t final_index = NOX_BC_CTX->data->count;
  if (!NoxBCCompiler_jump_patch_handles(
    final_index,
    NOX_BC_JUMP_BREAK | NOX_BC_JUMP_COND
  )) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: cannot patch handles\n"
    );

    NoxBCCompiler_jump_pop();
    return NOX_BOOL_FALSE;
  }

  NoxBCCompiler_jump_pop();
  return NOX_BOOL_TRUE;
}

/*==================================
==================================*/