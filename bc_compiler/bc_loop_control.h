#pragma once

#include "../structures/bc_structures.h"
#include "../structures/ast_structures.h"

#include "../aux_files/debug.h"

#include "bc_aux.h"
#include "bc_flow.h"

static inline Nox_BooleanType
NoxBCCompiler_compile_continue
(const NoxObject_AST_node* n) {
  NOX_BCCOMPILER_FUNC_INIT(
    NOX_BOOL_FALSE,
    n, NOX_AST_CONTINUE
  );

  NoxObject_bc_loop_context* top =
    NoxBCCompiler_loop_top();

  if (top == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: top = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxObject_bc_instr jmp;
  jmp.opcode = NOX_BC_JUMP;

  jmp.first.unused = NOX_BOOL_FALSE;
  jmp.first.type = NOX_BC_OPERAND_JUMP;
  jmp.first.data.jump.index = top->condition_start;

  jmp.second.unused = NOX_BOOL_TRUE;
  jmp.second.type = NOX_BC_OPERAND_UNUSED;
  jmp.second.data.unused = 0;

  if (!NoxBCCompiler_emit(&jmp, NULL)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "cannot emit continue jump instruction\n"
    );

    return NOX_BOOL_FALSE;
  }

  return NOX_BOOL_TRUE;
}


static inline Nox_BooleanType
NoxBCCompiler_compile_break
(const NoxObject_AST_node* n) {
  NOX_BCCOMPILER_FUNC_INIT(
    NOX_BOOL_FALSE,
    n, NOX_AST_BREAK
  );

  NoxObject_bc_loop_context* top =
    NoxBCCompiler_loop_top();

  if (top == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: top = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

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
      "cannot emit break jump instruction\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (!NoxBCCompiler_loop_handle_push(&jmp_handle)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: cannot push break jump handle in loop handle's array\n"
    );

    return NOX_BOOL_FALSE;
  }

  return NOX_BOOL_TRUE;
}


static inline Nox_BooleanType
NoxBCCompiler_loop_patch_handles(size_t index) {
  NOX_BCCOMPILER_LOOP_EVALUATE(NOX_BOOL_FALSE);
  
  if (NOX_BC_CTX->loop_stack->count == 0) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "loop stack count = 0\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxObject_bc_loop_context* top =
    NoxBCCompiler_loop_top();

  if (top == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: top = null\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (top->handles == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "top handles = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (!NoxDynaArr_is_valid(top->handles)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid top handle's array\n"
    );

    return NOX_BOOL_FALSE;
  }

  for (size_t i = 0; i < top->handles->count; i++) {
    size_t* handle = (size_t*)NoxDynaArr_get(top->handles, i);
    if (handle == NULL) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "handle %zu = NULL\n", i
      );

      return NOX_BOOL_FALSE;
    }

    NoxObject_bc_instr* instr = NoxBCCompiler_instr_get(*handle);
    if (instr == NULL) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "instruction of handle %zu = NULL\n",
        *handle
      );

      return NOX_BOOL_FALSE;
    }

    if ((instr->opcode != NOX_BC_JUMP &&
         instr->opcode != NOX_BC_JUMP_IF_FALSE) ||
        instr->first.type != NOX_BC_OPERAND_JUMP) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "invalid jump instruction\n"
      );

      return NOX_BOOL_FALSE;
    }

    instr->first.data.jump.index = index;
  }

  NoxDynaArr_free(top->handles);
  top->handles = NULL;
  return NOX_BOOL_TRUE;
}