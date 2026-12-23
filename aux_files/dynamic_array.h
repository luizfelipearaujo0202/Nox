#pragma once

#ifndef NOX_DYNAMIC_ARRAY_ENABLED
#  define NOX_DYNAMIC_ARRAY_ENABLED 1
#endif

#include "globals.h"
#include "../structures/structures.h"
#include <string.h>
#include <stdint.h>
#include <stddef.h>
#include <limits.h>

static inline Nox_BooleanType
  NoxDynaArr_is_valid
    (const NoxObject_dynamic_array* arr)
    { if (arr == NULL || 
        arr->count > arr->capacity)
      { return NOX_BOOL_FALSE; }

    if (arr->capacity == 0 && arr->data != NULL)
      { return NOX_BOOL_FALSE; }

    else if (arr->element_size == 0)
      { return NOX_BOOL_FALSE; }

    else if 
      ( arr->capacity > 0 &&
        arr->data == NULL ) 
      { return NOX_BOOL_FALSE; }

    return NOX_BOOL_TRUE; }


static inline Nox_BooleanType
  NoxDynaArr_realloc
    (NoxObject_dynamic_array* arr) {
      if (!NoxDynaArr_is_valid(arr))
      { return NOX_BOOL_FALSE; }

    if (arr->count == arr->capacity) {
        size_t cap = 4;

        if (arr->capacity > SIZE_MAX / 2) 
          {return NOX_BOOL_FALSE;}
        else cap = (arr->capacity == 0)
            ? 4
            : arr->capacity * 2;

        size_t size = 0;
        if (cap > \
          SIZE_MAX / arr->element_size) 
          { return NOX_BOOL_FALSE; } 
        else size =
            cap * arr->element_size;

        // The allocator takes an int; a larger size_t would
        // truncate and silently under-allocate the buffer.
        if (size > (size_t)INT_MAX)
          { return NOX_BOOL_FALSE; }

        void* data = NOX_MEM_DYNA_REALLOC(
            arr->data,
            size
        );

        if (data == NULL) 
          { return NOX_BOOL_FALSE; }

        arr->data = data;
        arr->capacity = cap;
    }

    return NOX_BOOL_TRUE;
    }


static inline Nox_BooleanType
  NoxDynaArr_clear (NoxObject_dynamic_array* arr)
    {
      if (!NoxDynaArr_is_valid(arr))
        { return NOX_BOOL_FALSE; }

      if (arr->destructor != NULL) {
        for (size_t i=0; i < arr->count; i++) {
          arr->destructor(
            (char*)arr->data + i * arr->element_size
          );
        }
      }
      // Without a destructor there is no owned payload,
      // but the backing allocation is still ours to free.
      NOX_MEM_DYNA_FREE(arr->data);

      arr->count = 0;
      arr->capacity = 0;
      arr->data = NULL;
      return NOX_BOOL_TRUE;
    }


static inline Nox_BooleanType
  NoxDynaArr_free(NoxObject_dynamic_array* arr)
    { if (arr == NULL)
        { return NOX_BOOL_TRUE; }
      
      if (!NoxDynaArr_clear(arr))
        { return NOX_BOOL_FALSE; }

      NOX_MEM_DYNA_FREE(arr);
      return NOX_BOOL_TRUE; }


static inline NoxObject_dynamic_array*
  NoxDynaArr_create(
    size_t element_size,
    NoxObject_dynamic_array_copy* copier,
    NoxObject_dynamic_array_destructor* destructor,
    NoxObject_dynamic_array_compare* comparator
  ) {
    if (element_size == 0)
      { return NULL; }

    NoxObject_dynamic_array* arr = 
      (NoxObject_dynamic_array*) \
      NOX_MEM_DYNA_ALLOC(
        sizeof(NoxObject_dynamic_array)
      );

    if (arr == NULL) 
      { return NULL; }

    arr->capacity = 0;
    arr->count = 0;
    arr->element_size = element_size;
    arr->copier = copier;
    arr->destructor = destructor;
    arr->comparator = comparator;
    arr->data = NULL;

    if (!NoxDynaArr_is_valid(arr))
      { NoxDynaArr_free(arr);
        return NULL; }

    return arr;
  }

static inline Nox_BooleanType
  NoxDynaArr_push(
    NoxObject_dynamic_array* arr,
    const void* x,
    size_t size
  ) {
    if (x == NULL ||
        !NoxDynaArr_is_valid(arr))
      { return NOX_BOOL_FALSE; }

    else if (arr->element_size != size)
      { return NOX_BOOL_FALSE; }

    else if (!NoxDynaArr_realloc(arr))
      { return NOX_BOOL_FALSE; }

    else if (arr->data == NULL)
      { return NOX_BOOL_FALSE; }


    char* pos =
      (char*)arr->data + arr->count * arr->element_size;
      
    if (arr->copier != NULL) {
      if (!arr->copier(pos, x))
        { return NOX_BOOL_FALSE; }
    } else {
      memcpy(pos, x, size);
    }

    arr->count++;
    return NOX_BOOL_TRUE;
  }


static inline void*
  NoxDynaArr_get(const NoxObject_dynamic_array* arr, 
    size_t index)
  {
    if (!NoxDynaArr_is_valid(arr))
      { return NULL; }

    else if (
      arr->data == NULL ||
      index >= arr->count
    )
      { return NULL; }

    return (char*) \
      arr->data + index * arr->element_size;
  }

static inline Nox_BooleanType
  NoxDynaArr_remove(NoxObject_dynamic_array* arr,
    size_t index)
  {
    void* element = 
      NoxDynaArr_get(arr, index);
    if (element == NULL) 
      { return NOX_BOOL_FALSE; }

    if (arr->destructor == NULL)
      { return  NOX_BOOL_FALSE; }
    arr->destructor(element);

    char* dest = (char*) \
      arr->data + index * arr->element_size;
    char* org = (char*) \
      dest + arr->element_size;
    memmove(dest, org,
      (arr->count - index - 1) * arr->element_size);

    arr->count--;

    return NOX_BOOL_TRUE;
  }


/*
Tira o elemento do array SEM chamar o destructor.
Usado para transferir posse (ex.: mover uma tabela
da pilha de escopos para a pilha de reuso).
@out recebe uma cópia do elemento antes da remoção.
*/
static inline Nox_BooleanType
  NoxDynaArr_detach(NoxObject_dynamic_array* arr,
    size_t index, void* out)
  {
    // Validate before touching arr->element_size/arr->data;
    // get() checks too, but detach uses both fields right after.
    if (!NoxDynaArr_is_valid(arr) || out == NULL)
      { return NOX_BOOL_FALSE; }

    void* element =
      NoxDynaArr_get(arr, index);
    if (element == NULL)
      { return NOX_BOOL_FALSE; }

    memcpy(out, element, arr->element_size);

    char* dest = (char*) \
      arr->data + index * arr->element_size;
    char* org = dest + arr->element_size;

    memmove(dest, org,
      (arr->count - index - 1) * arr->element_size);

    arr->count--;

    return NOX_BOOL_TRUE;
  }


static inline int
  NoxDynaArr_find(NoxObject_dynamic_array* arr,
      const void* criteria) {
    if (!NoxDynaArr_is_valid(arr) ||
        arr->comparator == NULL ||
        criteria == NULL)
      { return -1; }

    for (size_t i = 0; i < arr->count; i++)
    {
      void* object =
        (char*)arr->data + i * arr->element_size;
      if (arr->comparator(object, criteria))
        { return i; }
    }

    return -1;
  }

static inline int
  NoxDynaArr_find_last(NoxObject_dynamic_array* arr,
    const void* criteria) {
    if (!NoxDynaArr_is_valid(arr) ||
        arr->comparator == NULL ||
        criteria == NULL)
      { return -1; }

    if (arr->count == 0)
      { return -1; }

    for (size_t i = arr->count; i > 0; i--)
    {
      size_t index = i - 1;
      void* object =
        (char*)arr->data + index * arr->element_size;
      if (arr->comparator(object, criteria))
        { return (int)index; }
    }

    return -1;
  }