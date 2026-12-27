#pragma once

#include "../structures/structures.h"
#include "../aux_files/mem_logger.h"

  typedef
enum {
NOX_TYPE_NONE,
NOX_TYPE_NULL,
NOX_TYPE_INT,
NOX_TYPE_FLOAT,
NOX_TYPE_STRING,
NOX_TYPE_BOOL,
NOX_TYPE_INVALID
} Nox_ValueType;

  typedef
union {
  long v_int;
  double v_float;
  char* v_string;
  Nox_BooleanType v_bool;
  Nox_BooleanType v_none;
  Nox_BooleanType v_null;
} NoxLangObject_var_value_data;

  typedef
struct {
  Nox_ValueType type;
  size_t ref_count;
  NoxLangObject_var_value_data data;
} NoxLangObject_var_value;

  typedef
struct NoxLangObject_variable {
  char* name;

  Nox_BooleanType explicit_type;
  Nox_ValueType declared_type;

  NoxLangObject_var_value* value;

  struct NoxLangObject_variable* next;
} NoxLangObject_variable;


/* 
'buckets': array de ponteiros 
  para nodes da hash table

'capacity': capacidade do array

'count': quantidade de buckets
  ocupados
*/
  typedef 
struct {
  NoxLangObject_variable** buckets;

  size_t capacity;
  size_t count;

  size_t bucket_size;
  size_t max_bucket_size;

  uint8_t hash_key[16];
  uint64_t k0; // key 0
  uint64_t k1; // key 1
} NoxObject_hash_table;


typedef struct {
  NoxObject_dynamic_array* stack;
  NoxObject_dynamic_array* pool;
  NoxObject_hash_table* top;
} NoxObject_scope_stack_context;

  typedef 
struct NoxObject_scope_stack_result {
  Nox_BooleanType found;
  NoxObject_hash_table* table;
  NoxLangObject_variable* var;
} NoxObject_scope_stack_result;
