#pragma once

#include <string.h>
#include "../aux_files/debug.h"
#include "../structures/ast_structures.h"
#include "../aux_files/dynamic_array.h"

/* Auxiliar function to get function name without prefix for debug. */
static inline const char*
NoxParser_auxiliar_get_function_name(const char* name) {
  const char* prefix = "NoxParser_";
  size_t prefix_len = strlen(prefix);

  if (name != NULL && strncmp(name, prefix, prefix_len) == 0)
    { return name + prefix_len; }

  return name;
}

/* Simple macro to reduce NOX_DEBUG_LOG calls in parser. */
#define NOX_PARSER_DEBUG_LOG(level, ...) \
do { \
  NOX_DEBUG_LOG(level, "PARSER", \
    NoxParser_auxiliar_get_function_name(__func__), \
    __VA_ARGS__ \
  ); \
} while (0)

/* -------------------------
Parser context auxiliar
------------------------- */
static inline Nox_BooleanType
NoxParser_context_is_valid(const NoxObject_parser_info* p) {
  NOX_PARSER_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "p=%s | tokens=%s | pos=%zu | count=%zu\n",
    (p == NULL) ? "NULL" : "ok",
    (p != NULL && p->tokens != NULL) ? "ok" : "NULL",
    (p != NULL) ? p->pos : 0,
    (p != NULL) ? p->count : 0
  );

  if (
    p == NULL ||
    p->tokens == NULL ||
    p->pos >= p->count ||
    p->count == 0
  ) { return NOX_BOOL_FALSE; }

  return NOX_BOOL_TRUE;
}
