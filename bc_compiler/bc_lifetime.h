#pragma once

#include "../error/error_structures.h"
#include "../structures/bc_structures.h"

#include "../aux_files/globals.h"
#include "../aux_files/dynamic_array.h"

#include "../error/error_registry.h"

extern NoxObject_bytecode_context* NOX_BC_CTX;

static inline Nox_BooleanType
NoxBCCompiler_instr_copy
  (void* dest, const void* src) {
  if (dest == NULL || src == NULL) 
    { return NOX_BOOL_FALSE; }

  NoxObject_bytecode_instr* d = 
    (NoxObject_bytecode_instr*)dest;

  const NoxObject_bytecode_instr* s =
    (const NoxObject_bytecode_instr*) src;

  *d = *s;

  if ((
    s->opcode == NOX_BC_LOAD ||
    s->opcode == NOX_BC_STORE
  ) && s->first.data.var_name.identifier != NULL
  ) {
    size_t n = strlen(s->first.data.var_name.identifier) + 1;

    char* copy = (char*)NOX_MEM_ALLOC(n);
    if (copy == NULL)
      { return NOX_BOOL_FALSE; }

    memcpy(copy, s->first.data.var_name.identifier, n);

    d->first.data.var_name.identifier = copy;
  }

  return NOX_BOOL_TRUE;
}


static inline void
NoxBCCompiler_instr_destroy(void* element) {
  if (element == NULL) return;

  NoxObject_bytecode_instr* e = 
    (NoxObject_bytecode_instr*)element;

  if ((
    e->opcode == NOX_BC_LOAD ||
    e->opcode == NOX_BC_STORE
  ) && e->first.data.var_name.identifier != NULL
  ) { NOX_MEM_FREE((void*)e->first.data.var_name.identifier); }
}

static inline Nox_BooleanType
NoxBCCompiler_context_init(void) {
  NOX_BCCOMPILER_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "iniciando contexto do compilador de bytecode\n"
  );

  NoxObject_dynamic_array* arr =
    NoxDynaArr_create(
      sizeof(NoxObject_bytecode_instr),
      NoxBCCompiler_instr_copy,
      NoxBCCompiler_instr_destroy,
      NULL
    );

  if (arr == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "falha ao criar array de instruções\n"
    );
    return NOX_BOOL_FALSE;
  }

  NOX_BC_CTX = (NoxObject_bytecode_context*)
    NOX_MEM_ALLOC(sizeof(*NOX_BC_CTX));

  if (NOX_BC_CTX == NULL) {
    NOX_BCCOMPILER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "falha ao alocar contexto\n"
    );

    if (!NoxDynaArr_free(arr)) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "falha ao liberar array de instruções\n"
      );
    }
    return NOX_BOOL_FALSE;
  }

  NOX_BC_CTX->data = arr;

  NOX_BCCOMPILER_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "contexto inicializado\n"
  );
  return NOX_BOOL_TRUE;
}


static inline void
NoxBCCompiler_context_destroy(void) {
  if (NOX_BC_CTX == NULL)
    { return; }

  if (NOX_BC_CTX->data != NULL) {
    if (!NoxDynaArr_free(NOX_BC_CTX->data)) {
      NOX_BCCOMPILER_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "falha ao liberar array de instruções\n"
      );
    }
  }

  NOX_MEM_FREE(NOX_BC_CTX);

  NOX_BC_CTX = NULL;
}