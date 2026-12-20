#pragma once

// parser/var/var.h

#include "../structures/structures.h"
#include "../aux_files/mem_logger.h"

  typedef
enum {
NOX_NONE_VALUE,
NOX_NULL_VALUE,
NOX_INT_VALUE,
NOX_FLOAT_VALUE,
NOX_STRING_VALUE,
NOX_BOOL_VALUE,
NOX_INVALID_VALUE
} Nox_ValueType;

  typedef
union {
  long v_int;
  double v_float;
  char* v_string;
  Nox_BooleanType v_bool;
  Nox_BooleanType v_none;
  Nox_BooleanType v_null;
} NoxLangObject_value_data;

  typedef
struct {
  Nox_ValueType type;
  size_t ref_count;
  NoxLangObject_value_data data;
} NoxLangObject_value;

  typedef
struct NoxLangObject_variable {
  char* name;

  Nox_BooleanType explicit_type;
  Nox_ValueType declared_type;

  NoxLangObject_value* value;

  NoxObject_token* token;
  NoxObject_token* declaration_token;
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


  typedef 
struct NoxObject_scope_stack_result {
  Nox_BooleanType found;
  NoxObject_hash_table* table;
  NoxLangObject_variable* var;
} NoxObject_scope_stack_result;


static inline NoxLangObject_value*
  NoxLang_value_create(
    Nox_ValueType type,
    NoxLangObject_value_data value
    ) {
    NoxLangObject_value* v = (NoxLangObject_value*) \
      NOX_MEM_ALLOC(sizeof(NoxLangObject_value));
    if (v == NULL)
      { return NULL; }

    v->type = type;
    v->ref_count = 1;

    // Deep copy pra strings
    if (type == NOX_STRING_VALUE && value.v_string != NULL) {
        v->data.v_string = strdup(value.v_string);
        if (v->data.v_string == NULL) {
            NOX_MEM_FREE(v);
            return NULL;
        }
    } else {
        v->data = value;
    }

    return v;
  }

static inline void
  NoxLang_value_clear
    (NoxLangObject_value* v) {
    if (v == NULL)
      { return; }

    if (v->type == NOX_STRING_VALUE) {
      NOX_MEM_FREE(v->data.v_string);
      v->data.v_string = NULL;
      return;
    }
    NoxLangObject_value_data data = {0};
    v->data = data; 
  }

static inline void
  NoxLang_value_release(
    NoxLangObject_value* v
  ) {
  if (v == NULL)
    { return; }

  // A zero count must not wrap around to SIZE_MAX.
  if (v->ref_count > 0 && --v->ref_count == 0)
    {
      NoxLang_value_clear(v);
      NOX_MEM_FREE(v);
    }
}


static inline Nox_BooleanType
  NoxLang_is_valid
    (NoxLangObject_variable* n)
{
  if (n == NULL)
    { return NOX_BOOL_FALSE; }

  else if (
    n->name == NULL ||
    n->value == NULL
  ) { return NOX_BOOL_FALSE;}

  return NOX_BOOL_TRUE;
}


static inline Nox_BooleanType
  NoxLang_free(
    NoxLangObject_variable* node
  ) {
  if (node == NULL)
    { return NOX_BOOL_FALSE; }

  if (node->value != NULL) 
    {NoxLang_value_release(node->value);}
  NOX_MEM_FREE(node->name);

  if (node->next != NULL) {
    NoxLang_free(node->next);
  }

  NOX_MEM_FREE(node);
  return NOX_BOOL_TRUE;
}

static inline void  
  NoxLang_free_single(
    NoxLangObject_variable* node
  ) {
  if (node == NULL)
    { return; }

  NoxLang_value_release(node->value);
  NOX_MEM_FREE(node->name);
  NOX_MEM_FREE(node);
}


static inline NoxLangObject_variable*
  NoxLang_create(
    const char* name,
    const NoxLangObject_value* value,
    const Nox_BooleanType explicit_type,
    const Nox_ValueType decl_type,
    const NoxObject_token* declaration_token,
    const NoxObject_token* token,
    NoxLangObject_variable* next
  )
{
  if (token == NULL)
    { return NULL; }

  if (name == NULL ||
      value == NULL ||
      token->start == NULL)
    { return NULL; }

  NoxLangObject_variable* node =
    (NoxLangObject_variable*)NOX_MEM_ALLOC(
      sizeof(NoxLangObject_variable)
    );
  if (node == NULL)
    { return NULL; }

  node->name = (char*)NOX_MEM_ALLOC(strlen(name) + 1);
  if (node->name == NULL)
    { NOX_MEM_FREE(node);
      return NULL; }
  strcpy(node->name, name);

  node->value = 
    NoxLang_value_create(value->type, value->data);
  if (node->value == NULL)
  {
    NoxLang_free(node);
    return NULL;
  }
  node->explicit_type = explicit_type;
  node->declared_type = decl_type;
  node->token = (NoxObject_token*)token;
  node->declaration_token = 
    declaration_token != NULL
    ? (NoxObject_token*)declaration_token
    : (NoxObject_token*)token;
  node->next = next;
  return node;
}