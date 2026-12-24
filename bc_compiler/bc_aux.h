#pragma once

#include "../structures/structures.h"
#include "../structures/bc_structures.h"

#include "../aux_files/dynamic_array.h"

#include <stddef.h>

extern NoxObject_bc_context* NOX_BC_CTX;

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

#define NOX_BCCOMPILER_LOOP_EVALUATE(value) \
do { \
  NOX_BCCOMPILER_EVALUATE(value); \
\
  if (NOX_BC_CTX->loop_stack == NULL) { \
    NOX_BCCOMPILER_DEBUG_LOG( \
      NOX_DEBUG_FATAL, \
      "loop_stack = NULL\n" \
    ); \
    return (value); \
  } \
\
  if (!NoxDynaArr_is_valid(NOX_BC_CTX->loop_stack)) { \
    NOX_BCCOMPILER_DEBUG_LOG( \
      NOX_DEBUG_FATAL, \
      "invalid loop stack\n" \
    ); \
    return (value); \
  } \
} while (0)

#define NOX_BCCOMPILER_FUNC_INIT(value, node, expected_node_type) \
  do { \
    if (!NoxBCCompiler_self_evaluation()) { \
      NOX_BCCOMPILER_DEBUG_LOG( \
        NOX_DEBUG_FATAL, \
        "invalid context\n" \
      ); \
      return (value); \
    } \
\
    if (node == NULL) { \
      NOX_BCCOMPILER_DEBUG_LOG( \
        NOX_DEBUG_FATAL, \
        "node = NULL\n" \
      ); \
      return (value); \
    } \
\
    if (node->type != expected_node_type) { \
      NOX_BCCOMPILER_DEBUG_LOG( \
        NOX_DEBUG_FATAL, \
        "node type != %s\n", \
        NoxDebug_ast_type_name(expected_node_type) \
      ); \
      return (value); \
    } \
  } while (0)

static inline NoxObject_bc_symbol*
NoxBCCompiler_symbol_get
(const char* identifier) {
  NOX_BCCOMPILER_EVALUATE(NULL);

  if (identifier == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "identifier = NULL\n"
    );

    return NULL;
  }

  int index = NoxDynaArr_find(
    NOX_BC_CTX->symbols,
    identifier
  );

  if (index == -1) {
    return NULL;
  }

  NoxObject_bc_symbol* s =
    *(NoxObject_bc_symbol**)
    NoxDynaArr_get(
      NOX_BC_CTX->symbols, index
    );

  return s;
}

static inline Nox_BooleanType
NoxBCCompiler_symbol_push
(const NoxObject_bc_symbol* s) {
  NOX_BCCOMPILER_EVALUATE(NOX_BOOL_FALSE);

  if (s == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "symbol = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (s->identifier == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "symbol identifier = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxObject_bc_symbol* found =
    NoxBCCompiler_symbol_get(s->identifier);

  if (found != NULL) {
    found->is_constant = s->is_constant;
    found->is_initialized = s->is_initialized;
    found->value = s->value;
    return NOX_BOOL_TRUE;
  }

  if (!NoxDynaArr_push(
    NOX_BC_CTX->symbols, 
    &s, sizeof(NoxObject_bc_symbol*)
  )) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "push failed\n"
    );

    return NOX_BOOL_FALSE;
  }

  return NOX_BOOL_TRUE;
}


static inline Nox_BooleanType
NoxBCCompiler_instr_push
  (const NoxObject_bc_instr* i, size_t* out_handle) {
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


static inline NoxObject_bc_instr*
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

  return (NoxObject_bc_instr*)
    NoxDynaArr_get(NOX_BC_CTX->data, index);
}


static inline Nox_BooleanType
NoxBCCompiler_emit
(NoxObject_bc_instr* i, size_t* handle) {
  if (!NoxBCCompiler_instr_push(i, handle)) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: push falhou\n"
    );
    return NOX_BOOL_FALSE;
  }

  return NOX_BOOL_TRUE;
}