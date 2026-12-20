#pragma once
// token_array.h

#include "../structures/structures.h"
#include "mem_logger.h"

#include <stdint.h>

typedef struct {
    NoxObject_token* data;
    size_t count;
    size_t capacity;
} NoxObject_token_array;


static inline Nox_BooleanType
  NoxToken_array_push(
    NoxObject_token_array* arr,
    NoxObject_token token
) {
  /* Guarda contra ponteiro nulo e overflow de capacidade/tamanho. */
  if (arr == NULL) {
    return NOX_BOOL_FALSE;
  }

  if (arr->count == arr->capacity) {
    size_t cap = arr->capacity == 0
      ? 16
      : arr->capacity * 2;

    /* Guard against size_t overflow before computing the allocation size. */
    if (cap < arr->capacity ||
        cap > (SIZE_MAX / sizeof(NoxObject_token))) {
      return NOX_BOOL_FALSE;
    }

    void* data = NOX_MEM_REALLOC(
      arr->data,
        cap * sizeof(NoxObject_token)
      );

    if (data == NULL) {
      return NOX_BOOL_FALSE;
    }

    arr->data = (NoxObject_token*)data;
    arr->capacity = cap;
  }

  arr->data[arr->count++] = token;
  return NOX_BOOL_TRUE;
}

static inline void NoxToken_array_free(NoxObject_token_array* arr) {
  if (arr == NULL) {
    return;
  }

  NOX_MEM_FREE(arr->data);

  arr->data = NULL;
  arr->count = 0;
  arr->capacity = 0;
}