#include "../aux_files/dynamic_array.h"
#include "../aux_files/debug.h"

#include "../structures/bc_structures.h"
#include "../structures/ast_structures.h"

#include "bc_aux.h"
#include "bc_lifetime.h"

#include "bc_flow.h"

/*==================================
=======     jump CONTROL     =======
==================================*/

NoxObject_bc_jump_context*
NoxBCCompiler_jump_top(void) {
  NOX_BCCOMPILER_JUMP_EVALUATE(NULL);

  if (NOX_BC_CTX->jump_stack->count == 0) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "jump stack count = 0\n"
    );

    return NULL;
  }

  NoxObject_bc_jump_context* lc =
    *(NoxObject_bc_jump_context**)
    NoxDynaArr_get(
      NOX_BC_CTX->jump_stack,
      NOX_BC_CTX->jump_stack->count - 1
    );

  if (lc == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "jump context %zu = NULL\n",
      NOX_BC_CTX->jump_stack->count - 1
    );

    return NULL;
  }

  return lc;
}


Nox_BooleanType
NoxBCCompiler_jump_push(size_t condition_start) {
  NOX_BCCOMPILER_JUMP_EVALUATE(NOX_BOOL_FALSE);

  NoxObject_dynamic_array* handles =
    NoxDynaArr_create(
      sizeof(size_t),
      NULL, NULL, NULL
    );

  if (handles == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "cannot alloc handle's array\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxObject_bc_jump_context* lc =
    (NoxObject_bc_jump_context*)
    NOX_MEM_ALLOC(sizeof(NoxObject_bc_jump_context));

  if (lc == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "cannot alloc new jump context\n"
    );

    NoxDynaArr_free(handles);
    return NOX_BOOL_FALSE;
  }

  lc->condition_start = condition_start;
  lc->handles = handles;

  if (!NoxDynaArr_push(
    NOX_BC_CTX->jump_stack, &lc,
    sizeof(NoxObject_bc_jump_context*)
  )) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to push jump context to jump stack\n"
    );

    NoxBCCompiler_jump_destroy(lc);
    NOX_MEM_FREE(lc);
    return NOX_BOOL_FALSE;
  }

  return NOX_BOOL_TRUE;
}


Nox_BooleanType
NoxBCCompiler_jump_pop(void) {
  NOX_BCCOMPILER_JUMP_EVALUATE(NOX_BOOL_FALSE);

  if (NOX_BC_CTX->jump_stack->count == 0) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "jump stack count = 0\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (!NoxDynaArr_remove(
    NOX_BC_CTX->jump_stack,
    NOX_BC_CTX->jump_stack->count - 1
  )) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "failed to remove jump context top\n"
    );

    return NOX_BOOL_FALSE;
  }

  return NOX_BOOL_TRUE;
}


Nox_BooleanType
NoxBCCompiler_jump_handle_push(size_t* handle) {
  if (handle == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "handle = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  NOX_BCCOMPILER_JUMP_EVALUATE(NOX_BOOL_FALSE);

  if (NOX_BC_CTX->jump_stack->count == 0) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "jump stack count = 0\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxObject_bc_jump_context* top =
    NoxBCCompiler_jump_top();

  if (top == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: top = null\n"
    );

    return NOX_BOOL_FALSE;
  }


  if (!NoxDynaArr_push(
    top->handles,
    handle,
    sizeof(size_t)
  )) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "cannot push handle to jump handles array\n"
    );

    return NOX_BOOL_FALSE;
  }

  return NOX_BOOL_TRUE;
}

/*==================================
==================================*/


/*==================================
=======   jump COMPILATION   =======
==================================*/

Nox_BooleanType
NoxBCCompiler_compile_continue
(const NoxObject_AST_node* n) {
  NOX_BCCOMPILER_FUNC_INIT(
    NOX_BOOL_FALSE,
    n, NOX_AST_CONTINUE
  );

  NoxObject_bc_jump_context* top =
    NoxBCCompiler_jump_top();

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


Nox_BooleanType
NoxBCCompiler_compile_break
(const NoxObject_AST_node* n) {
  NOX_BCCOMPILER_FUNC_INIT(
    NOX_BOOL_FALSE,
    n, NOX_AST_BREAK
  );

  NoxObject_bc_jump_context* top =
    NoxBCCompiler_jump_top();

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

  if (!NoxBCCompiler_jump_handle_push(&jmp_handle)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: cannot push break jump handle in jump handle's array\n"
    );

    return NOX_BOOL_FALSE;
  }

  return NOX_BOOL_TRUE;
}


Nox_BooleanType
NoxBCCompiler_jump_patch_handles(size_t index) {
  NOX_BCCOMPILER_JUMP_EVALUATE(NOX_BOOL_FALSE);
  
  if (NOX_BC_CTX->jump_stack->count == 0) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "jump stack count = 0\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxObject_bc_jump_context* top =
    NoxBCCompiler_jump_top();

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
         instr->opcode != NOX_BC_JUMP_IF_TRUE &&
         instr->opcode != NOX_BC_JUMP_IF_FALSE) ||
        instr->first.type != NOX_BC_OPERAND_JUMP) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "invalid jump instruction: opcode=%s\n",
        NoxDebug_bc_opcode_name(instr->opcode)
      );

      return NOX_BOOL_FALSE;
    }

    instr->first.data.jump.index = index;
  }

  NoxDynaArr_free(top->handles);
  top->handles = NULL;
  return NOX_BOOL_TRUE;
}

/*==================================
==================================*/