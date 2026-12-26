#pragma once

/*
 * mem_logger.h – Logger de alocações de memória para o Nox
 * ------------------------------------------------------
 * Refatorado para corrigir stack‑use‑after‑scope, double‑free e
 * melhorar a segurança do logger.
 */

#if !defined(NOX_MEM_LOGGER_INTERNAL) || (NOX_MEM_LOGGER_INTERNAL == 0)
#  undef NOX_MEM_LOGGER_INTERNAL
#  define NOX_MEM_LOGGER_INTERNAL 1
#endif

#include "../aux_files/globals.h"

#include <stdlib.h>             /* malloc / free */
#include "../structures/structures.h" /* NoxObject_memory_record   */
#include "dynamic_array.h"
#include <pthread.h>               /* mutex */
#include <limits.h>                /* INT_MAX */

/* ----------------------------------------------------------------------
 *  Contexto global do logger (mantém o mesmo nome e tipo)
 * ---------------------------------------------------------------------- */
extern NoxObject_memory_context* NOX_MEM_CTX;
extern pthread_mutex_t NOX_MEM_MTX;

/* ----------------------------------------------------------------------
 *  Autopush – registra a alocação/realloc/free
 *  Agora aloca o registro na heap para evitar stack‑use‑after‑scope.
 * ---------------------------------------------------------------------- */
/* NoxObject_memory_record.size is int; clamp so a huge size_t never turns negative. */
static inline int
NoxMem_record_size(size_t size) {
    return (size > (size_t)INT_MAX) ? INT_MAX : (int)size;
}

static inline Nox_BooleanType
NoxMem_autopush(
  void*  ptr,
  size_t size,
  const char* caller,
  const char* func,
  int    reg
) {
  if (!reg) return NOX_BOOL_TRUE;   /* nada a registrar */

  if (NOX_MEM_CTX == NULL || NOX_MEM_CTX->data == NULL)
    { return NOX_BOOL_FALSE; }

  /* aloca registro em heap; será liberado pelo destructor do dynamic array */
  NoxObject_memory_record* r = (NoxObject_memory_record*)malloc(sizeof(NoxObject_memory_record));
  if (!r) return NOX_BOOL_FALSE;

  r->ptr    = ptr;
  r->size   = NoxMem_record_size(size);
  r->caller = caller;
  r->func   = func;
  r->freed  = 0;   /* ainda não liberado */

  int ok = 1;

  pthread_mutex_lock(&NOX_MEM_MTX);
  if (NOX_MEM_CTX->data->count == NOX_MEM_CTX->data->capacity) {
    size_t cap = 4;

    if (NOX_MEM_CTX->data->capacity > SIZE_MAX / 2) 
      { ok = 0; goto final; }
    else cap = (NOX_MEM_CTX->data->capacity == 0)
        ? 4
        : NOX_MEM_CTX->data->capacity * 2;

    size_t size = 0;
    if (cap > \
      SIZE_MAX / NOX_MEM_CTX->data->element_size) 
      { ok = 0; goto final;  } 
    else size =
        cap * NOX_MEM_CTX->data->element_size;

    // The allocator takes an int; a larger size_t would
    // truncate and silently under-allocate the buffer.
    if (size > (size_t)INT_MAX)
      { ok = 0; goto final; }

    void* data = realloc(
        NOX_MEM_CTX->data->data,
        size
    );

    if (data == NULL) 
      { ok = 0; goto final; }

    NOX_MEM_CTX->data->data = data;
    NOX_MEM_CTX->data->capacity = cap;
  };

  if (!NoxDynaArr_push(
    NOX_MEM_CTX->data,
    &r,
    sizeof(NoxObject_memory_record*)
  )) { ok = 0; goto final; }

final:
  pthread_mutex_unlock(&NOX_MEM_MTX);

  if (!ok) {
    free(r);               /* falha ao inserir – limpa memória */
    return NOX_BOOL_FALSE;
  }
  return NOX_BOOL_TRUE;
}

/* ----------------------------------------------------------------------
 *  FREE – registra liberação e marca registro como freed
 * ---------------------------------------------------------------------- */
static inline void
NoxMem_free(
  void*  ptr,
  const char* caller,
  int    reg
) {
  NOX_DEBUG_LOG(
    NOX_DEBUG_MEMORY,
    "MEM",
    "free",
    "liberando %p | %s\n",
      ptr, caller
  );

  /* Guard against uninitialized logger */
  if (!NOX_MEM_CTX || !NOX_MEM_CTX->data) {
    free(ptr);
    return;
  }

  if (reg && ptr) {
    pthread_mutex_lock(&NOX_MEM_MTX);
    /* Endereços são reaproveitados: só o registro mais recente é válido. */
    size_t count = NOX_MEM_CTX->data->count;
    for (size_t i = count; i > 0; --i) {
      NoxObject_memory_record* const* pp = ( NoxObject_memory_record* const*)
          NoxDynaArr_get(NOX_MEM_CTX->data, i - 1);
      if (pp && *pp && !(*pp)->freed && (*pp)->ptr == ptr) {
        (*pp)->freed = 1;
        break;
      }
    }
    pthread_mutex_unlock(&NOX_MEM_MTX);
  }

  free(ptr);
}


static inline void*
NoxMem_alloc(
    size_t size,
    const char* caller,
    int    reg
) {
  NOX_DEBUG_LOG(
    NOX_DEBUG_MEMORY,
    "MEM",
    "alloc",
    "alocando %zu bytes | %s\n",
    size, caller
  );

  void* ptr = malloc(size);
  if (ptr == NULL) return NULL;

  if (!NoxMem_autopush(
      ptr,
      size,
      caller,
      __func__,
      reg
    ))
  {
    NOX_MEM_FREE_NOREGISTRY(ptr);
    return NULL;
  }

  return ptr;
}


static inline void*
NoxMem_realloc(
  void*  ptr,
  size_t size,
  const char* caller,
  int    reg
) {
  NOX_DEBUG_LOG(
    NOX_DEBUG_MEMORY,
    "MEM",
    "realloc",
    "realocando %zu bytes em %p | %s\n",
    size, ptr, caller
  );

  if (ptr == NULL)
    { return NoxMem_alloc(size, caller, reg); }

  // C realloc(ptr, 0) frees the block; do not leak the old pointer.
  if (size == 0) {
    NoxMem_free(ptr, caller, reg);
    return NULL;
  }

  void* new_ptr = realloc(ptr, size);
  
  if (new_ptr == NULL)
    { return NULL; }

  if (reg && NOX_MEM_CTX && NOX_MEM_CTX->data) {
    int found = 0;
    pthread_mutex_lock(&NOX_MEM_MTX);

    /* Endereços são reaproveitados: só o registro mais recente é válido. */
    for (
      size_t i = NOX_MEM_CTX->data->count;
      i > 0;
      i--
    ) {
      NoxObject_memory_record** pp =
        (NoxObject_memory_record**)
        NoxDynaArr_get(NOX_MEM_CTX->data, i - 1);

      if (pp && *pp && !(*pp)->freed && (*pp)->ptr == ptr) {
        (*pp)->ptr = new_ptr;
        (*pp)->size = NoxMem_record_size(size);
        (*pp)->freed = 0;
        found = 1;
        break;
      }
    }

    pthread_mutex_unlock(&NOX_MEM_MTX);

    if (!found) {
      NoxMem_autopush(
        new_ptr,
        size,
        caller,
        __func__,
        reg
      );
    }
  }

  return new_ptr;
}



static inline void
NoxMem_destructor(void* element) {
    if (!element) return;
    NoxObject_memory_record* r = *(NoxObject_memory_record**)element;
    if (r) free(r);
}

static inline Nox_BooleanType
NoxMem_copier(void* dest, const void* src) {
    if (!src) return NOX_BOOL_FALSE;
    *(NoxObject_memory_record**)dest = *(NoxObject_memory_record**)src;
    return NOX_BOOL_TRUE;
}


static inline int
NoxMem_init(void) {
    NoxObject_dynamic_array* arr = NoxDynaArr_create(
        sizeof(NoxObject_memory_record*),   /* armazenamos ponteiros */
        NoxMem_copier,
        NoxMem_destructor,
        NULL
    );

    if (!arr) return 0;

    static NoxObject_memory_context context = {0};
    NOX_MEM_CTX = &context;
    NOX_MEM_CTX->data = arr;
    NOX_MEM_CTX->initialized = 1;
    return 1;
}

/* ----------------------------------------------------------------------
 *  Destroy – libera a estrutura dinâmica (não libera os ponteiros do usuário)
 * ---------------------------------------------------------------------- */
static inline void
NoxMem_destroy(void) {
    if (!NOX_MEM_CTX) return;
    if (!NoxDynaArr_free(NOX_MEM_CTX->data)) {
        NOX_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "MEM",
            "destroy",
            "não foi possível liberar *-data\n"
        );
    }
    // Clear everything so a second destroy/verify never touches dead memory.
    NOX_MEM_CTX->data = NULL;
    NOX_MEM_CTX->initialized = 0;
    NOX_MEM_CTX = NULL;
}

/* ----------------------------------------------------------------------
 *  Verify – imprime somente entradas que ainda não foram liberadas
 * ---------------------------------------------------------------------- */
static inline void
NoxMem_verify(void) {
    if (!NOX_MEM_CTX || !NOX_MEM_CTX->initialized) {
        NOX_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "MEM",
            "verify",
            "contexto de memória não inicializado\n"
        );
        return;
    }

    if (!NoxDynaArr_is_valid(NOX_MEM_CTX->data)) {
        NOX_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "MEM",
            "verify",
            "data do contexto inválida\n"
        );
        return;
    }

    if (NOX_MEM_CTX->data->count == 0) {
        NOX_DEBUG_LOG(NOX_DEBUG_INFO,
            "MEM",
            "verify",
            "array vazio\n"
        );
        return;
    }

    pthread_mutex_lock(&NOX_MEM_MTX);
    for (int i = 0; i < (int)NOX_MEM_CTX->data->count; ++i) {
        NoxObject_memory_record* const* pp = ( NoxObject_memory_record* const*)
            NoxDynaArr_get(NOX_MEM_CTX->data, i);
        if (!pp || !*pp) continue;
        const NoxObject_memory_record* r = *pp;
        if (r->freed) continue;   /* já liberado */

        NOX_DEBUG_LOG(
            NOX_DEBUG_FATAL | NOX_DEBUG_MEMORY,
            "MEM",
            "verify",
            "--- {POSSÍVEL VAZAMENTO} ---\n"
        );
        NOX_DEBUG_LOG(
            NOX_DEBUG_FATAL | NOX_DEBUG_MEMORY,
            "MEM",
            "verify",
            "Caller: '%s' | Função chamada: '%s'\n",
            r->caller,
            r->func
        );
        NOX_DEBUG_LOG(
            NOX_DEBUG_FATAL | NOX_DEBUG_MEMORY,
            "MEM",
            "verify",
            "Ponteiro vazado: %p\n",
            r->ptr
        );
        NOX_DEBUG_LOG(
            NOX_DEBUG_FATAL | NOX_DEBUG_MEMORY,
            "MEM",
            "verify",
            "Tamanho da memória alocada: %zu bytes\n",
            (size_t)r->size
        );
        NOX_DEBUG_LOG(
            NOX_DEBUG_FATAL | NOX_DEBUG_MEMORY,
            "MEM",
            "verify",
            "----------------------------\n"
        );
    }
    pthread_mutex_unlock(&NOX_MEM_MTX);
}

/* ----------------------------------------------------------------------
 *  Macros de conveniência – substituem malloc / free / realloc no código‑base
 * ---------------------------------------------------------------------- */
#define NOX_MEM_ALLOC_FILE(sz)     NoxMem_alloc((sz), __FILE__, 1)
#define NOX_MEM_FREE_FILE(p)       NoxMem_free((p), __FILE__, 1)
#define NOX_MEM_REALLOC_FILE(p,sz)  NoxMem_realloc((p), (sz), __FILE__, 1)

/* ----------------------------------------------------------------------
 *  Uso típico (exemplo no main.c):
 *      NoxMem_init();
 *      NoxMem_verify();   // imprime heap restante antes de sair
 *      NoxMem_destroy();  // limpa a estrutura interna
 * ---------------------------------------------------------------------- */
