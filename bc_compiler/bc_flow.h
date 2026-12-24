#pragma once

#include "../aux_files/dynamic_array.h"

#include "../structures/bc_structures.h"
#include "bc_aux.h"
#include "bc_lifetime.h"

static inline NoxObject_bc_loop_context*
NoxBCCompiler_loop_top(void) {
  NOX_BCCOMPILER_LOOP_EVALUATE(NULL);

  if (NOX_BC_CTX->loop_stack->count == 0) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "loop stack count = 0\n"
    );

    return NULL;
  }

  NoxObject_bc_loop_context* lc =
    *(NoxObject_bc_loop_context**)
    NoxDynaArr_get(
      NOX_BC_CTX->loop_stack,
      NOX_BC_CTX->loop_stack->count - 1
    );

  if (lc == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "loop context %zu = NULL\n",
      NOX_BC_CTX->loop_stack->count - 1
    );

    return NULL;
  }

  return lc;
}


static inline Nox_BooleanType
NoxBCCompiler_loop_push(size_t condition_start) {
  NOX_BCCOMPILER_LOOP_EVALUATE(NOX_BOOL_FALSE);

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

  NoxObject_bc_loop_context* lc =
    (NoxObject_bc_loop_context*)
    NOX_MEM_ALLOC(sizeof(NoxObject_bc_loop_context));

  if (lc == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "cannot alloc new loop context\n"
    );

    NoxDynaArr_free(handles);
    return NOX_BOOL_FALSE;
  }

  lc->condition_start = condition_start;
  lc->handles = handles;

  if (!NoxDynaArr_push(
    NOX_BC_CTX->loop_stack, &lc,
    sizeof(NoxObject_bc_loop_context*)
  )) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to push loop context to loop stack\n"
    );

    NoxBCCompiler_loop_destroy(lc);
    NOX_MEM_FREE(lc);
    return NOX_BOOL_FALSE;
  }

  return NOX_BOOL_TRUE;
}


static inline Nox_BooleanType
NoxBCCompiler_loop_pop(void) {
  NOX_BCCOMPILER_LOOP_EVALUATE(NOX_BOOL_FALSE);

  if (NOX_BC_CTX->loop_stack->count == 0) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "loop stack count = 0\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (!NoxDynaArr_remove(
    NOX_BC_CTX->loop_stack,
    NOX_BC_CTX->loop_stack->count - 1
  )) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "failed to remove loop context top\n"
    );

    return NOX_BOOL_FALSE;
  }

  return NOX_BOOL_TRUE;
}


static inline Nox_BooleanType
NoxBCCompiler_loop_handle_push(size_t* handle) {
  if (handle == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "handle = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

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


  if (!NoxDynaArr_push(
    top->handles,
    handle,
    sizeof(size_t)
  )) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "cannot push handle to loop handles array\n"
    );

    return NOX_BOOL_FALSE;
  }

  return NOX_BOOL_TRUE;
}