#include "../aux_files/globals.h"
#include "../aux_files/dynamic_array.h"

#include "../structures/structures.h"
#include "../structures/bc_structures.h"

#include "bc_lifetime.h"

NoxObject_bc_context* NOX_BC_CTX = NULL;

Nox_BooleanType NoxBCCompiler_context_init(void) {
  NOX_BCCOMPILER_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "starting context\n"
  );

  NoxObject_dynamic_array* symbols =
    NoxDynaArr_create(
      sizeof(NoxObject_bc_symbol*),
      NoxBCCompiler_symbol_copy,
      NoxBCCompiler_symbol_destroy,
      NoxBCCompiler_symbol_compare
    );

  if (symbols == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failure while creating symbol's array\n"
    );
    return NOX_BOOL_FALSE;
  }

  NoxObject_dynamic_array* loop_stack =
    NoxDynaArr_create(
      sizeof(NoxObject_bc_loop_context*),
      NULL, // copy only pointer value
      NoxBCCompiler_loop_destroy,
      NULL
    );

  if (loop_stack == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failure while creating instruction's array\n"
    );

    if (!NoxDynaArr_free(symbols)) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "cannot free symbol's array\n"
      );
    }
    return NOX_BOOL_FALSE;
  }

  NoxObject_dynamic_array* arr =
    NoxDynaArr_create(
      sizeof(NoxObject_bc_instr),
      NoxBCCompiler_instr_copy,
      NoxBCCompiler_instr_destroy,
      NULL
    );

  if (arr == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failure while creating instruction's array\n"
    );

    if (!NoxDynaArr_free(symbols)) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "cannot free symbol's array\n"
      );
    }

    if (!NoxDynaArr_free(loop_stack)) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "cannot free loop stack\n"
      );
    }
    return NOX_BOOL_FALSE;
  }

  NOX_BC_CTX = (NoxObject_bc_context*)
    NOX_MEM_ALLOC(sizeof(*NOX_BC_CTX));

  if (NOX_BC_CTX == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "cannot allocate context\n"
    );

    if (!NoxDynaArr_free(arr)) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "cannot free instruction's array\n"
      );
    }

    if (!NoxDynaArr_free(symbols)) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "cannot free symbol's array\n"
      );
    }

    if (!NoxDynaArr_free(loop_stack)) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "cannot free loop stack\n"
      );
    }
    return NOX_BOOL_FALSE;
  }

  NOX_BC_CTX->data = arr;
  NOX_BC_CTX->symbols = symbols;
  NOX_BC_CTX->loop_stack = loop_stack;

  NOX_BCCOMPILER_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "context started\n"
  );
  return NOX_BOOL_TRUE;
}


void NoxBCCompiler_context_destroy(void) {
  if (NOX_BC_CTX == NULL)
    { return; }

  if (NOX_BC_CTX->data != NULL) {
    if (!NoxDynaArr_free(NOX_BC_CTX->data)) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "cannot free instruction's array\n"
      );
    }
  }

  if (NOX_BC_CTX->symbols != NULL) {
    if (!NoxDynaArr_free(NOX_BC_CTX->symbols)) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "cannot free symbol's array\n"
      );
    }
  }

  if (NOX_BC_CTX->loop_stack != NULL) {
    if (!NoxDynaArr_free(NOX_BC_CTX->loop_stack)) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "cannot free loop stack\n"
      );
    }
  }

  NOX_MEM_FREE(NOX_BC_CTX);

  NOX_BC_CTX = NULL;
}
