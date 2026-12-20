#pragma once

#include "../var/var_table.h"
#include "structures.h"
#include "ast_structures.h"
#include "../aux_files/dynamic_array.h"

typedef enum {
NOX_CALC_OK,
NOX_CALC_A_NOT_NUMBER,
NOX_CALC_B_NOT_NUMBER,
NOX_CALC_DIVISION_BY_ZERO,
NOX_CALC_INVALID_EXPRESSION,
NOX_CALC_INVALID_AST_TYPE,
NOX_CALC_INVALID_ACCESS,
NOX_CALC_OUT_OF_MEMORY
} Nox_CalcStatus;

typedef struct {
  Nox_CalcStatus status;
  Nox_BooleanType is_float;
  float result;
} NoxObject_calc_result;

typedef enum {
  NOX_FLOW_NONE,
  NOX_FLOW_BREAK,
  NOX_FLOW_CONTINUE
} Nox_ExecFlow;

// Context
typedef struct {
  NoxObject_AST_program* program;

  size_t index;
  NoxObject_AST_node* node;

  Nox_ExecFlow flow;

  NoxObject_dynamic_array* scope; // HashTable's array
  NoxObject_hash_table* table;

  // Empty hashtables kept for reuse (free list)
  NoxObject_dynamic_array* scope_pool;

  NoxObject_error_context* errors;
  Nox_BooleanType diagnostic;

  uint8_t unique_hashtable_key[16];
} NoxObject_exec_context;