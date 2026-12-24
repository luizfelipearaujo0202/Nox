#pragma once

#include "../error/error_structures.h"
#include "../structures/bc_structures.h"

#include "../aux_files/globals.h"
#include "../aux_files/dynamic_array.h"

#include "../error/error_registry.h"

#include <string.h>

extern NoxObject_bc_context* NOX_BC_CTX;

/*
 * Copia/destrói payload heap de operandos.
 *
 * Campos de string (ownership do array):
 * - first.data.identifier  quando opcode é DECL/LOAD/STORE
 * - first.data.explicit_t.identifier quando opcode é EXPL_T
 * - *.data.string.value quando operand.type é STRING
 *
 * Demais campos são por valor (union) e já ficam ok no *d = *s.
 */
static inline Nox_BooleanType
NoxBCCompiler_copy_cstr(const char** dest, const char* src) {
  if (dest == NULL)
    { return NOX_BOOL_FALSE; }

  if (src == NULL) {
    *dest = NULL;
    return NOX_BOOL_TRUE;
  }

  size_t n = strlen(src) + 1;
  char* copy = (char*)NOX_MEM_ALLOC(n);
  if (copy == NULL)
    { return NOX_BOOL_FALSE; }

  memcpy(copy, src, n);
  *dest = copy;
  return NOX_BOOL_TRUE;
}

static inline void
NoxBCCompiler_free_cstr(const char** p) {
  if (p == NULL || *p == NULL)
    { return; }

  NOX_MEM_FREE((void*)*p);
  *p = NULL;
}

static inline Nox_BooleanType
NoxBCCompiler_operand_copy
  (NoxObject_bc_operand* d,
   const NoxObject_bc_operand* s,
   Nox_BC opcode,
   Nox_BooleanType is_first) {
  if (d == NULL || s == NULL)
    { return NOX_BOOL_FALSE; }

  /* String literal (PUSH "abc") */
  if (s->type == NOX_BC_OPERAND_STRING) {
    if (!NoxBCCompiler_copy_cstr(&d->data.string.value, s->data.string.value))
      { return NOX_BOOL_FALSE; }
  }

  if (!is_first)
    { return NOX_BOOL_TRUE; }

  /* Primeiro operando carrega identificador por opcode. */
  switch (opcode) {
    case NOX_BC_LOAD:
    case NOX_BC_STORE:
    case NOX_BC_DECL:
    case NOX_BC_CONST:
      if (!NoxBCCompiler_copy_cstr(&d->data.identifier, s->data.identifier))
        { return NOX_BOOL_FALSE; }
      break;

    case NOX_BC_EXPL_T:
      if (!NoxBCCompiler_copy_cstr(
            &d->data.explicit_t.identifier,
            s->data.explicit_t.identifier))
        { return NOX_BOOL_FALSE; }
      break;

    default:
      break;
  }

  return NOX_BOOL_TRUE;
}

static inline void
NoxBCCompiler_operand_destroy
  (NoxObject_bc_operand* o,
   Nox_BC opcode,
   Nox_BooleanType is_first) {
  if (o == NULL)
    { return; }

  if (o->type == NOX_BC_OPERAND_STRING) {
    NoxBCCompiler_free_cstr(&o->data.string.value);
  }

  if (!is_first)
    { return; }

  switch (opcode) {
    case NOX_BC_LOAD:
    case NOX_BC_STORE:
    case NOX_BC_DECL:
    case NOX_BC_CONST:
      NoxBCCompiler_free_cstr(&o->data.identifier);
      break;

    case NOX_BC_EXPL_T:
      NoxBCCompiler_free_cstr(&o->data.explicit_t.identifier);
      break;

    default:
      break;
  }
}

static inline Nox_BooleanType
NoxBCCompiler_instr_copy
  (void* dest, const void* src) {
  if (dest == NULL || src == NULL) 
    { return NOX_BOOL_FALSE; }

  NoxObject_bc_instr* d = 
    (NoxObject_bc_instr*)dest;

  const NoxObject_bc_instr* s =
    (const NoxObject_bc_instr*) src;

  /* copia por valor (ints/bools/enums/ponteiros) */
  *d = *s;

  /*
   * Desvincula só os ponteiros heap que serão deep-copiados.
   * Não zera membros "de outro tipo" da union: isso corromperia
   * o payload por-valor (int/float/bool/jump...).
   */
  if (s->first.type == NOX_BC_OPERAND_STRING)
    d->first.data.string.value = NULL;
  if (s->second.type == NOX_BC_OPERAND_STRING)
    d->second.data.string.value = NULL;

  if (s->opcode == NOX_BC_LOAD ||
      s->opcode == NOX_BC_STORE ||
      s->opcode == NOX_BC_DECL ||
      s->opcode == NOX_BC_CONST) {
    d->first.data.identifier = NULL;
  } else if (s->opcode == NOX_BC_EXPL_T) {
    d->first.data.explicit_t.identifier = NULL;
  }

  if (!NoxBCCompiler_operand_copy(&d->first, &s->first, s->opcode, NOX_BOOL_TRUE))
    { return NOX_BOOL_FALSE; }

  if (!NoxBCCompiler_operand_copy(&d->second, &s->second, s->opcode, NOX_BOOL_FALSE)) {
    NoxBCCompiler_operand_destroy(&d->first, s->opcode, NOX_BOOL_TRUE);
    return NOX_BOOL_FALSE;
  }

  return NOX_BOOL_TRUE;
}


static inline void
NoxBCCompiler_instr_destroy(void* element) {
  if (element == NULL) return;

  NoxObject_bc_instr* e = 
    (NoxObject_bc_instr*)element;

  NoxBCCompiler_operand_destroy(&e->first, e->opcode, NOX_BOOL_TRUE);
  NoxBCCompiler_operand_destroy(&e->second, e->opcode, NOX_BOOL_FALSE);
}


static inline Nox_BooleanType
NoxBCCompiler_symbol_copy
  (void* dest, const void* src) {
  if (dest == NULL || src == NULL) 
    { return NOX_BOOL_FALSE; }

  NoxObject_bc_symbol** d =
    (NoxObject_bc_symbol**)dest;

  const NoxObject_bc_symbol* s =
    *(const NoxObject_bc_symbol**)src;

  if (s == NULL || s->identifier == NULL)
    { return NOX_BOOL_FALSE; }

  *d = (NoxObject_bc_symbol*)
    NOX_MEM_ALLOC(sizeof(**d));

  if (*d == NULL)
    { return NOX_BOOL_FALSE; }

  **d = *s;

  size_t n = strlen(s->identifier) + 1;

  char* copy = (char*)NOX_MEM_ALLOC(n);

  if (copy == NULL) {
    NOX_MEM_FREE(*d);
    *d = NULL;
    return NOX_BOOL_FALSE;
  }

  memcpy(copy, s->identifier, n);
  (*d)->identifier = copy;

  return NOX_BOOL_TRUE;
}

static inline void
NoxBCCompiler_symbol_destroy(void* element) {
  if (element == NULL) return;

  NoxObject_bc_symbol* s =
    *(NoxObject_bc_symbol**)element;

  if (s == NULL) return;

  if (s->identifier != NULL)
    { NOX_MEM_FREE(s->identifier); }

  NOX_MEM_FREE(s);
}

static inline Nox_BooleanType
NoxBCCompiler_symbol_compare
(const void* element, const void* criteria) {
  if (element == NULL || criteria == NULL)
    { return NOX_BOOL_FALSE; }

  const NoxObject_bc_symbol* e =
    *(const NoxObject_bc_symbol**)element;

  const char* c =
    (const char*)criteria;

  if (strcmp(e->identifier, c) == 0)
    { return NOX_BOOL_TRUE; }

  return NOX_BOOL_FALSE;
}


static inline void
NoxBCCompiler_loop_destroy(
  void* element
) {
  if (element == NULL)
    return;

  NoxObject_bc_loop_context** ptr =
    (NoxObject_bc_loop_context**)element;

  if (*ptr == NULL)
    return;

  NoxObject_bc_loop_context* loop = *ptr;

  if (loop->handles != NULL)
    NoxDynaArr_free(loop->handles);

  NOX_MEM_FREE(loop);
  loop = NULL;
}


static inline Nox_BooleanType
NoxBCCompiler_context_init(void) {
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


static inline void
NoxBCCompiler_context_destroy(void) {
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
