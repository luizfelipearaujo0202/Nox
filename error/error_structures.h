#pragma once

#include "../structures/structures.h"
#include "../aux_files/dynamic_array.h"
#include <stdlib.h>

  
  typedef 
struct {
  size_t start;
  size_t length;
} NoxObject_error_source_line;

  typedef 
struct {
  const char* filename;
  const char* src;
  NoxObject_error_source_line* line;
} NoxObject_error_source;

  typedef
struct {
  char* msg;
  int line;

  int column_start;
  int column_end;
} NoxObject_error_note;

  typedef
struct {
  NoxObject_dynamic_array* data;
} NoxObject_error_note_array;

typedef enum {
NOX_ERROR_WARNING,
NOX_ERROR_LEXER,
NOX_ERROR_SYNTAX,
NOX_ERROR_SEMANTIC,
NOX_ERROR_TYPE,
NOX_ERROR_NAME,
NOX_ERROR_VALUE,
NOX_ERROR_RUNTIME,
NOX_ERROR_EXPRESSION
} Nox_ErrorType;

typedef enum {
NOX_ERROR,
NOX_WARNING
} Nox_ErrorSeverity;

  typedef 
struct {
  char* filename;

  Nox_ErrorType type;
  Nox_ErrorSeverity severity;
  char* msg;
  int line;

  int column_start;
  int column_end;

  NoxObject_error_note_array* notes;
} NoxObject_error;

  typedef
struct {
  NoxObject_error* error;
  size_t id;
  Nox_BooleanType fatal;
} NoxObject_error_registration;

  typedef 
struct {
  NoxObject_dynamic_array* data;
  size_t next_id;
} NoxObject_error_registry;

typedef
  enum {
    NOX_REG_FIND_ID,
    NOX_REG_FIND_FATAL,
    NOX_REG_FIND_TYPE,
    NOX_REG_FIND_MSG
} Nox_ErrorFindMode;

typedef
  struct {
  Nox_ErrorFindMode mode;
  union {
    Nox_ErrorType type;
    size_t id;
    Nox_BooleanType fatal;
    const char* msg;
  } expected;
} NoxObject_error_find_config;

  typedef
struct {
  char* filename;
  NoxObject_error_registry* registry;
} NoxObject_error_context;