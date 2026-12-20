#pragma once

// error_aux.h

#include "../aux_files/globals.h"
#include "../aux_files/mem_logger.h"

#include "../structures/structures.h"
#include "error_structures.h"

#include <string.h>

static inline NoxObject_error_source_line* 
  NoxError_get_source_line
      ( const char* src, 
        int line) {
    if (src == NULL || 
        line <= 0)
      { return NULL; }

    NoxObject_error_source_line* sl =
      (NoxObject_error_source_line*)NOX_MEM_ALLOC
        (sizeof(NoxObject_error_source_line));

    if (sl == NULL) { return NULL; }

    sl->length = 0;
    sl->start = 0;

    Nox_BooleanType found =
      NOX_BOOL_FALSE;
    size_t i = 0;
    int ln = 1;
    for (; ; i++) {
      /*
      A linha pedida pode estar vazia: nesse caso o
      primeiro caractere já é '\n' (ou '\0' no fim).
      */
      if (ln == line)
      {
        found = NOX_BOOL_TRUE;
        size_t j = 0;
        sl->start = i;
        while (src[i+j] != '\n' && src[i+j] != '\0')
        { j++; }

        sl->length = j;
        break;
      }

      if (src[i] == '\0')
        { break; }

      if (src[i] == '\n')
        { ln++; }
    }
    if (!found)
      { NOX_MEM_FREE(sl); return NULL; }
    return sl;
  }

static inline Nox_BooleanType
  NoxError_is_source_valid(NoxObject_error_source* s)
  { if (s != NULL && 
        s->src != NULL &&
        s->line != NULL)
      { return NOX_BOOL_TRUE; }
    return NOX_BOOL_FALSE; }

static inline NoxObject_error_source*
  NoxError_create_source(const char* src, int line)
    { if (src == NULL) return NULL;

      NoxObject_error_source_line* sl =
        NoxError_get_source_line(src, line);
      if (sl == NULL) return NULL;

      NoxObject_error_source* s =
        (NoxObject_error_source*)NOX_MEM_ALLOC(sizeof(NoxObject_error_source));
      if (s == NULL) 
        { NOX_MEM_FREE(sl);
          return NULL; }

      s->src = src;
      s->line = sl;
      return s;
    }

static inline Nox_BooleanType
  NoxError_free_source(NoxObject_error_source* s)
    { if (s == NULL) return NOX_BOOL_FALSE;
      NOX_MEM_FREE(s->line);
      NOX_MEM_FREE(s);
      return NOX_BOOL_TRUE; }



static inline const char*
  NoxError_get_type(const NoxObject_error* e)
  {
    if (e == NULL) return NULL;
    switch (e->severity) {
      case NOX_ERROR: {
        switch (e->type) {
          case NOX_ERROR_LEXER: return "lexical error";
          case NOX_ERROR_SYNTAX: return "syntax error";
          case NOX_ERROR_SEMANTIC: return "semantic error";
          case NOX_ERROR_TYPE: return "type error";
          case NOX_ERROR_NAME: return "name error";
          case NOX_ERROR_VALUE: return "value error";
          case NOX_ERROR_RUNTIME: return "runtime error";
          case NOX_ERROR_EXPRESSION: return "expression error";
          default: return "";
        }
      }

      case NOX_WARNING: return "warning";
    }
    return "";
  }

static inline Nox_BooleanType
  NoxError_is_valid(
      const NoxObject_error* e,
      Nox_BooleanType msg
    ) { if (e != NULL && (!msg || e->msg != NULL))
        { return NOX_BOOL_TRUE; }
      return NOX_BOOL_FALSE; }

static inline Nox_BooleanType
  NoxError_is_pos_valid
        ( const NoxObject_error* e,
          int line_len)
  { if (!NoxError_is_valid(e, NOX_BOOL_TRUE) ||
        line_len < 0 ||
        e->line <= 0 ||
        e->column_start <= 0 ||
        e->column_start > line_len + 1 ||
        e->column_end < 0)
      { return NOX_BOOL_FALSE; }

    if (e->column_end > 0 &&
        e->column_end < e->column_start)
      { return NOX_BOOL_FALSE; }

    return NOX_BOOL_TRUE; }


static inline Nox_BooleanType
  NoxError_note_is_valid(
    NoxObject_error_note* n
  ) {
  if (n == NULL) 
    { return NOX_BOOL_FALSE; }

  else if (n->msg == NULL)
    { return NOX_BOOL_FALSE; }

  if (
    (n->line != -1 && n->line <= 0) ||
    (n->column_start != -1 && n->column_start <= 0) ||
    n->column_end < 0
  ) { return NOX_BOOL_FALSE; }

  return NOX_BOOL_TRUE;
}

static inline NoxObject_error_note*
  NoxError_create_note(
    const char* msg,
    int line,
    int c_start,
    int c_end
  ) {
  if (msg == NULL) return NULL;

  NoxObject_error_note* note = 
    (NoxObject_error_note*)
    NOX_MEM_ALLOC(sizeof(NoxObject_error_note));

  if (note == NULL) return NULL;

  if (
    (line != -1 && line <= 0) || 
    (c_start != -1 && c_start <= 0) || 
    c_end < 0
  ) {
    NOX_MEM_FREE(note);
    return NULL; }

  /*
   * Posse: a nota é dona da sua mensagem, alocada pelo mesmo logger
   * usado no destructor (evita misturar malloc puro e NOX_MEM_FREE).
   */
  size_t len = strlen(msg) + 1;
  note->msg = (char*)NOX_MEM_ALLOC(len);
  if (note->msg == NULL) {
    NOX_MEM_FREE(note);
    return NULL; }
  memcpy(note->msg, msg, len);

  note->column_start = c_start;
  note->column_end = c_end;
  note->line = line;

  return note;
}
