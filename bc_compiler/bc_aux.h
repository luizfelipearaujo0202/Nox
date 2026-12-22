#pragma once

#include "../structures/structures.h"
#include "../structures/bc_structures.h"

#include "../aux_files/dynamic_array.h"

#include <stddef.h>

extern NoxObject_bytecode_context* NOX_BC_CTX;

static inline Nox_BooleanType
NoxBCCompiler_self_evaluation(void) {
  if (NOX_BC_CTX == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "context = NULL\n"
    );
    return NOX_BOOL_FALSE;
  }

  if (NOX_BC_CTX->data == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "context->data = NULL\n"
    );
    return NOX_BOOL_FALSE;
  }

  if (!NoxDynaArr_is_valid(NOX_BC_CTX->data)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid context->data\n"
    );
    return NOX_BOOL_FALSE;
  }

  return NOX_BOOL_TRUE;
}

#define NOX_BCCOMPILER_EVALUATE(value) \
  do { \
    if (!NoxBCCompiler_self_evaluation()) { \
      NOX_BCCOMPILER_DEBUG_LOG( \
        NOX_DEBUG_FATAL, \
        "invalid context\n" \
      ); \
      return (value); \
    } \
} while (0)


static inline Nox_BooleanType
NoxBCCompiler_instr_push
  (const NoxObject_bytecode_instr* i, size_t* out_handle) {
  if (i == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "instruction = NULL\n"
    );
    return NOX_BOOL_FALSE;
  }

  NOX_BCCOMPILER_EVALUATE(NOX_BOOL_FALSE);

  if (!NoxDynaArr_push(
      NOX_BC_CTX->data,
      i, sizeof(*i))
    ) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "falha no push para array de instruções\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (out_handle != NULL) 
    { *out_handle = NOX_BC_CTX->data->count - 1; }
  return NOX_BOOL_TRUE;
}


static inline NoxObject_bytecode_instr*
NoxBCCompiler_instr_get(size_t index) {

  NOX_BCCOMPILER_EVALUATE(NULL);

  if (index >= NOX_BC_CTX->data->count) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "index out of range: i=%zu | max_i=%d\n",
      index, (int)NOX_BC_CTX->data->count - 1
    );

    return NULL;
  }

  return (NoxObject_bytecode_instr*)
    NoxDynaArr_get(NOX_BC_CTX->data, index);
}


static inline Nox_BooleanType
NoxBCCompiler_emit
(NoxObject_bytecode_instr* i, size_t* handle) {
  if (!NoxBCCompiler_instr_push(i, handle)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: push falhou\n"
    );
    return NOX_BOOL_FALSE;
  }

  return NOX_BOOL_TRUE;
}