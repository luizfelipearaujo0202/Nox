#pragma once

#include "../structures/structures.h"
#include "error_structures.h"

#include "../main_files/error.h"
#include "error_aux.h"

#include "../aux_files/dynamic_array.h"
#include "../aux_files/mem_logger.h"

#include <stdint.h>
#include <string.h>

// error/error_registry.h

// Dynamic Array Structures ======

// NoxDynaArr Destructor
static inline void NoxError_regarray_destructor(void* element)
{
  if (element == NULL)
    { return; }

  NoxObject_error_registration* e =
    (NoxObject_error_registration*)element;

  if (e->error == NULL)
    { return; }
  
  NoxError_free(e->error);
}

// NoxDynaArr Copier
static inline Nox_BooleanType
  NoxError_regarray_copy(void* dest, const void* src)
{
  if (dest == NULL || src == NULL)
    { return NOX_BOOL_FALSE; }

  NoxObject_error_registration* d = // destination
    (NoxObject_error_registration*)dest;

  NoxObject_error_registration* e = // element
    (NoxObject_error_registration*)src;

  if (e->error == NULL)
    { return NOX_BOOL_FALSE; }

  if (e->error->msg == NULL)
    { return NOX_BOOL_FALSE; }

  d->id = e->id;
  d->fatal = e->fatal;

  NoxObject_error_note* note_copy = NULL;
  if (e->error->notes != NULL && 
      e->error->notes->data != NULL && 
      e->error->notes->data->count > 0) {
      
      NoxObject_error_note* orig = *(NoxObject_error_note**)
        NoxDynaArr_get(e->error->notes->data, 0);
      if (orig != NULL) {
          note_copy = NoxError_create_note(
              orig->msg,
              orig->line,
              orig->column_start,
              orig->column_end
          );
      }
  }

  d->error = NoxError_create(
    e->error->filename,
    e->error->type,
    e->error->severity,
    e->error->msg,
    e->error->line,
    e->error->column_start,
    e->error->column_end,
    note_copy
  );


  if (d->error == NULL) {
    // NoxError_create releases the note on every failure path.
    return NOX_BOOL_FALSE;
  }

  /*
  O NoxError_create carrega só a primeira nota;
  as demais são copiadas aqui.
  */
  if (e->error->notes != NULL &&
      e->error->notes->data != NULL &&
      d->error->notes != NULL &&
      d->error->notes->data != NULL) {
    for (size_t i = 1; i < e->error->notes->data->count; i++) {
      NoxObject_error_note* orig = *(NoxObject_error_note**)
        NoxDynaArr_get(e->error->notes->data, i);
      if (orig == NULL)
        { continue; }

      NoxObject_error_note* extra = NoxError_create_note(
        orig->msg,
        orig->line,
        orig->column_start,
        orig->column_end
      );
      if (extra == NULL)
        { continue; }

      if (!NoxDynaArr_push(
        d->error->notes->data,
        &extra,
        sizeof(NoxObject_error_note*)
      )) {
        NoxError_release_note(extra);
        continue;
      }

      // The array deep-copies the note; the temporary is ours.
      NoxError_release_note(extra);
    }
  }

  return NOX_BOOL_TRUE;
}

// NoxDynaArr Comparator Criteria
// parameter 'config' defined in 'structures.h'

static inline Nox_BooleanType
  NoxError_regarray_criteria
    ( const NoxObject_error_registration* r,
      const NoxObject_error_find_config* config)
  {
    if (r == NULL || 
        config == NULL)
    { return NOX_BOOL_FALSE; }
    if (!NoxError_is_valid(r->error,
            NOX_BOOL_FALSE)) {
      return NOX_BOOL_FALSE;
    }

    switch (config->mode) {
      case NOX_REG_FIND_FATAL: {
        return (r->fatal == config->expected.fatal)
          ? NOX_BOOL_TRUE
          : NOX_BOOL_FALSE;
      }

      case NOX_REG_FIND_ID: {
        return (r->id == config->expected.id)
          ? NOX_BOOL_TRUE
          : NOX_BOOL_FALSE;
      }

      case NOX_REG_FIND_MSG: {
        if (r->error->msg == NULL ||
            config->expected.msg == NULL)
          { return NOX_BOOL_FALSE; }
        return strcmp(r->error->msg,config->expected.msg)==0
          ? NOX_BOOL_TRUE
          : NOX_BOOL_FALSE;
      }

      case NOX_REG_FIND_TYPE: {
        return (r->error->type == config->expected.type)
          ? NOX_BOOL_TRUE
          : NOX_BOOL_FALSE;
      }

      default: return NOX_BOOL_FALSE;
    }
  }

// NoxDynaArr Comparator
/* 
'criteria' param is a struct, defined
in 'structures.h' named:
'NoxObject_error_find_config'
*/ 
static inline Nox_BooleanType
  NoxError_regarray_comparator
    (const void* element, const void* criteria)
  {
    if (element == NULL ||
        criteria == NULL)
      { return NOX_BOOL_FALSE; }

    NoxObject_error_registration* e =
      (NoxObject_error_registration*)element;

    NoxObject_error_find_config* c =
    (NoxObject_error_find_config*)criteria;

    return \
      NoxError_regarray_criteria(e, c);
  }
// ===============================

static inline Nox_BooleanType
  NoxError_regarray_is_valid
    (NoxObject_error_registry* arr)
  { if (arr == NULL || arr->data == NULL)
      { return NOX_BOOL_FALSE; }
    return NoxDynaArr_is_valid(arr->data); }

static inline int
  NoxError_get_index
    (NoxObject_error_registry* arr,
    NoxObject_error_registration* e) {
  if (!NoxError_regarray_is_valid(arr))
    { return -1; }
  if (e == NULL)
    { return -1; }
  else if (
    !NoxError_is_valid(e->error, NOX_BOOL_FALSE)
  ) { return -1; }

  NoxObject_error_find_config c = {
    .mode = NOX_REG_FIND_ID,
    .expected = {
      .id = e->id
    }
  };

  int index = NoxDynaArr_find(arr->data, &c);
  return index;
}


static inline Nox_BooleanType
  NoxError_regarray_clear
    (NoxObject_error_registry* arr) {
    if (!NoxError_regarray_is_valid(arr) ||
        !NoxDynaArr_free(arr->data))
      { return NOX_BOOL_FALSE; }

    arr->data = NULL;
    arr->next_id = 0;
    return NOX_BOOL_TRUE;
  }


static inline Nox_BooleanType
  NoxError_regarray_free
    (NoxObject_error_registry* arr) {
    if (!NoxError_regarray_clear(arr))
      { return NOX_BOOL_FALSE; }

    NOX_MEM_FREE(arr);
    return NOX_BOOL_TRUE;
  }


static inline NoxObject_error_registry*
  NoxError_create_regarray()
  {
    NoxObject_error_registry* arr = 
      (NoxObject_error_registry*) \
      NOX_MEM_ALLOC(sizeof(NoxObject_error_registry));

    if (arr == NULL) 
      { return NULL; }

    arr->data = NoxDynaArr_create(
      sizeof(NoxObject_error_registration),
      NoxError_regarray_copy,
      NoxError_regarray_destructor,
      NoxError_regarray_comparator
    );

    if (arr->data == NULL)
      { NOX_MEM_FREE(arr);
        return NULL; }

    arr->next_id = 0;

    return arr;
  }


static inline Nox_BooleanType
  NoxError_register(
    NoxObject_error_registry* arr,
    NoxObject_error* error
  ) {
    if (!NoxError_regarray_is_valid(arr) ||
        !NoxError_is_valid(error, NOX_BOOL_FALSE))
    { return NOX_BOOL_FALSE; }

    NoxObject_error_registration reg;
    reg.fatal = (error->severity == NOX_ERROR)
      ? NOX_BOOL_TRUE
      : NOX_BOOL_FALSE;
    reg.error = error;
    reg.id = arr->next_id + 1;

    if (!NoxDynaArr_push(
        arr->data,
        &reg,
        sizeof(reg)
      ))
      { return NOX_BOOL_FALSE; }

    arr->next_id++;
    return NOX_BOOL_TRUE;
  }


static inline Nox_BooleanType
  NoxError_regarray_remove(
    NoxObject_error_registry* arr,
    NoxObject_error_registration* e
  ) {
  if (!NoxError_regarray_is_valid(arr) ||
      e == NULL)
  { return NOX_BOOL_FALSE; }

  if (!NoxError_is_valid(e->error, NOX_BOOL_FALSE))
  { return NOX_BOOL_FALSE; }

  int index = NoxError_get_index(arr, e);

  if (index == -1)
    { return NOX_BOOL_FALSE; }

  return NoxDynaArr_remove(arr->data, index);
}


static inline NoxObject_error_registration*
  NoxError_get_first
    (NoxObject_error_registry* arr) {
    if (!NoxError_regarray_is_valid(arr))
      { return NULL; }
    else return (NoxObject_error_registration*) \
      NoxDynaArr_get(arr->data, 0);
  }

static inline NoxObject_error_registration*
  NoxError_get_last
    (NoxObject_error_registry* arr) {
    if (!NoxError_regarray_is_valid(arr))
      { return NULL; }
    else return (NoxObject_error_registration*) \
      NoxDynaArr_get(arr->data, arr->data->count - 1);
  }

static inline NoxObject_error_registration*
  NoxError_get_first_fatal
    (NoxObject_error_registry* arr) {
    if (!NoxError_regarray_is_valid(arr))
      { return NULL; }

    NoxObject_error_find_config c = {
      .mode = NOX_REG_FIND_FATAL,
      .expected = {
        .fatal = NOX_BOOL_TRUE,
      }
    };

    int index = NoxDynaArr_find(arr->data, &c);
    if (index != -1)
      { return (NoxObject_error_registration*)\
        NoxDynaArr_get(arr->data, index); }
    return NULL;
  }

static inline NoxObject_error_registration*
  NoxError_get_last_fatal
  (NoxObject_error_registry* arr) {
    if (!NoxError_regarray_is_valid(arr))
      { return NULL; }

    NoxObject_error_find_config c = {
      .mode = NOX_REG_FIND_FATAL,
      .expected = {
        .fatal = NOX_BOOL_TRUE,
      }
    };

    int index = NoxDynaArr_find_last(arr->data, &c);
    if (index != -1)
      { return (NoxObject_error_registration*)\
        NoxDynaArr_get(arr->data, index); }
    return NULL;
  }