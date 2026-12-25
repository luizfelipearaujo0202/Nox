#pragma once

// parser/var/var.h

#include "../structures/structures.h"
#include "../structures/var_structures.h"

#include "../aux_files/mem_logger.h"


static inline NoxLangObject_var_value*
  NoxLang_var_value_create(
    Nox_ValueType type,
    NoxLangObject_var_value_data value
    ) {
    NoxLangObject_var_value* v = (NoxLangObject_var_value*) \
      NOX_MEM_ALLOC(sizeof(NoxLangObject_var_value));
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
  NoxLang_var_value_clear
    (NoxLangObject_var_value* v) {
    if (v == NULL)
      { return; }

    if (v->type == NOX_STRING_VALUE) {
      NOX_MEM_FREE(v->data.v_string);
      v->data.v_string = NULL;
      return;
    }
    NoxLangObject_var_value_data data = {0};
    v->data = data; 
  }

static inline void
  NoxLang_var_value_release(
    NoxLangObject_var_value* v
  ) {
  if (v == NULL)
    { return; }

  // A zero count must not wrap around to SIZE_MAX.
  if (v->ref_count > 0 && --v->ref_count == 0)
    {
      NoxLang_var_value_clear(v);
      NOX_MEM_FREE(v);
    }
}


static inline Nox_BooleanType
  NoxLang_var_is_valid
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
  NoxLang_var_free(
    NoxLangObject_variable* node
  ) {
  if (node == NULL)
    { return NOX_BOOL_FALSE; }

  if (node->value != NULL) 
    {NoxLang_var_value_release(node->value);}
  NOX_MEM_FREE(node->name);

  if (node->next != NULL) {
    NoxLang_var_free(node->next);
  }

  NOX_MEM_FREE(node);
  return NOX_BOOL_TRUE;
}

static inline void  
  NoxLang_var_free_single(
    NoxLangObject_variable* node
  ) {
  if (node == NULL)
    { return; }

  NoxLang_var_value_release(node->value);
  NOX_MEM_FREE(node->name);
  NOX_MEM_FREE(node);
}


static inline NoxLangObject_variable*
  NoxLang_var_create(
    const char* name,
    const NoxLangObject_var_value* value,
    const Nox_BooleanType explicit_type,
    const Nox_ValueType decl_type,
    NoxLangObject_variable* next
  )
{
  if (name == NULL ||
      value == NULL)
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
    NoxLang_var_value_create(value->type, value->data);
  if (node->value == NULL)
  {
    NoxLang_var_free(node);
    return NULL;
  }
  node->explicit_type = explicit_type;
  node->declared_type = decl_type;
  node->next = next;
  return node;
}