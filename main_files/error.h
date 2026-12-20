#pragma once

// error.h

#include "../error/error_structures.h"
#include "../structures/structures.h"
#include "../error/error_aux.h"
#include "../error/error_renderer.h"
#include "../aux_files/mem_logger.h"
#include <stdio.h>
#include <string.h>


static inline Nox_BooleanType
  NoxError_note_copy(void* dest, const void* src)
  {
    if (dest == NULL || src == NULL)
      { return NOX_BOOL_FALSE; }

    /*
     * Posse profunda: o array é dono da nota, então copiamos msg também.
     * Assim o destructor pode liberar sem medo de double-free.
     */
    const NoxObject_error_note* orig = (const NoxObject_error_note*)src;
    NoxObject_error_note* copy =
      (NoxObject_error_note*)NOX_MEM_ALLOC(sizeof(NoxObject_error_note));
    if (copy == NULL)
      { return NOX_BOOL_FALSE; }

    size_t len = strlen(orig->msg) + 1;
    copy->msg = (char*)NOX_MEM_ALLOC(len);
    if (copy->msg == NULL) {
      NOX_MEM_FREE(copy);
      return NOX_BOOL_FALSE;
    }
    memcpy(copy->msg, orig->msg, len);

    copy->line = orig->line;
    copy->column_start = orig->column_start;
    copy->column_end = orig->column_end;

    *(NoxObject_error_note**)dest = copy;
    return NOX_BOOL_TRUE;
  }

// Libera a nota apontada pelo ponteiro no slot
static inline void
  NoxError_note_destructor(void* element) {
    if (element == NULL) return;

    NoxObject_error_note* n = *(NoxObject_error_note**)element;
    
    if (n != NULL) {
      NOX_MEM_FREE(n->msg);
      NOX_MEM_FREE(n);
    }
  }

// Release a note passed in by the caller on any error path.
static inline void
  NoxError_release_note(NoxObject_error_note* note) {
    if (note == NULL)
      { return; }
    NOX_MEM_FREE(note->msg);
    NOX_MEM_FREE(note);
  }

static inline Nox_BooleanType
  NoxError_set_message(NoxObject_error* e, const char* msg) 
  {
    if (msg == NULL)
      { return NOX_BOOL_FALSE; }

    if (!NoxError_is_valid(e, NOX_BOOL_FALSE))
      { return NOX_BOOL_FALSE; }

    e->msg = (char*)NOX_MEM_ALLOC(strlen(msg) + 1);
    if (e->msg == NULL)
      { return NOX_BOOL_FALSE; }
    strcpy(e->msg, msg);
    return NOX_BOOL_TRUE;
  }

static inline Nox_BooleanType
  NoxError_set_position(
      NoxObject_error* e, 
      int line,
      int column_start,
      int column_end
    ) {
    if (!NoxError_is_valid(e, NOX_BOOL_TRUE) || 
        line <= 0 ||
        column_start <= 0 || column_end < 0) 
    { return NOX_BOOL_FALSE; }

    e->line = line;

    e->column_start = column_start;
    e->column_end = column_end;
    return NOX_BOOL_TRUE;
  }

static inline Nox_BooleanType
  NoxError_free(NoxObject_error* e)
  { if (!NoxError_is_valid(e, NOX_BOOL_FALSE))
      { return NOX_BOOL_FALSE; }
    NOX_MEM_FREE(e->msg);

    if (e->notes != NULL) {
      if (e->notes->data != NULL)
        {NoxDynaArr_free(e->notes->data);}
      NOX_MEM_FREE(e->notes);
    }
    NOX_MEM_FREE(e);
    return NOX_BOOL_TRUE; }

static inline NoxObject_error*
  NoxError_create(
    const char* filename,
    Nox_ErrorType type,
    Nox_ErrorSeverity severity,
    const char* msg,
    int line,
    int c_start,
    int c_end,
    NoxObject_error_note* note
  ) {
    if (msg == NULL) {
      NoxError_release_note(note);
      return NULL;
    }

    if (note != NULL && !NoxError_note_is_valid(note)) {
      NoxError_release_note(note);
      return NULL;
    }

    NoxObject_error* e =
      (NoxObject_error*)NOX_MEM_ALLOC(sizeof(NoxObject_error));

    if (e == NULL) {
      NoxError_release_note(note);
      return NULL;
    }

    e->filename = (char*)filename;

    e->type = type;
    e->msg = NULL;
    e->severity = severity;

    if (!NoxError_set_message(e, msg) ||
        !NoxError_set_position(e, line,
                  c_start, c_end)
      )
      { NOX_MEM_FREE(e->msg);
        NOX_MEM_FREE(e);
        NoxError_release_note(note);
        return NULL; }

    if (note == NULL){
      e->notes = NULL;
      return e;
    }

    e->notes = (NoxObject_error_note_array*)
      NOX_MEM_ALLOC(sizeof(NoxObject_error_note_array));

    if (e->notes == NULL) {
      NoxError_release_note(note);
      return e;
    }

    e->notes->data = NoxDynaArr_create(
      sizeof(NoxObject_error_note*),
      NoxError_note_copy,
      NoxError_note_destructor,
      NULL
    );

    if (e->notes->data == NULL) {
      NoxError_free(e);
      NoxError_release_note(note);
      return NULL;
    }

    if (!NoxDynaArr_push(
      e->notes->data,
      note,
      sizeof(NoxObject_error_note*)
      )) { NoxError_free(e);
          NoxError_release_note(note);
          return NULL; }

    // Ownership ends here: the array holds a deep copy of the note.
    NoxError_release_note(note);
    return e;
  }