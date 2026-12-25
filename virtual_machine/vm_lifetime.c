#include "../structures/structures.h"
#include "../structures/vm_structures.h"

#include "../aux_files/globals.h"
#include "../aux_files/dynamic_array.h"

#include "../var/var_scope.h"

#include "vm_lifetime.h"

#include <string.h>

NoxObject_vm_context* NOX_VM_CTX = NULL;

static inline Nox_BooleanType
NoxVM_value_copier(void* dest, const void* src) {
  if (src == NULL || dest == NULL)
    return NOX_BOOL_FALSE;

  const NoxObject_vm_value* s = src;
  NoxObject_vm_value* d = dest;

  *d = *s;

  if (s->type != NOX_STRING_VALUE)
    return NOX_BOOL_TRUE;

  d->data.string = NULL;

  if (s->data.string == NULL)
    return NOX_BOOL_TRUE;

  char* str = NOX_MEM_ALLOC(strlen(s->data.string) + 1);

  if (str == NULL)
    return NOX_BOOL_FALSE;

  strcpy(str, s->data.string);
  d->data.string = str;

  return NOX_BOOL_TRUE;
}

static inline void
NoxVM_value_destructor(void* element) {
  if (element == NULL)
    return;

  NoxObject_vm_value* e = element;

  if (e->type != NOX_STRING_VALUE ||
      e->data.string == NULL)
    return;

  NOX_MEM_FREE((void*)e->data.string);
  e->data.string = NULL;
}

Nox_BooleanType NoxVM_context_init(
  NoxObject_dynamic_array* bcs
) {
  NOX_VM_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "starting vm context\n"
  );

  if (bcs == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "bytecode array = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (!NoxDynaArr_is_valid(bcs)) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid bytecode array\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxObject_dynamic_array* arr =
    NoxDynaArr_create(
      sizeof(NoxObject_vm_value),
      NoxVM_value_copier,
      NoxVM_value_destructor,
      NULL
    );

  if (arr == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "cannot create value stack\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxObject_scope_stack_context* ss_ctx =
    NoxScopeStack_create();

  if (ss_ctx == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "cannot create scope stack\n"
    );

    NoxDynaArr_free(arr);
    return NOX_BOOL_FALSE;
  }


  NoxObject_hash_table* global_table =
    NoxHashTable_create(
      0, 0, 20, 0
    ); // hash table constructor automatically reajusts the parameters

  if (global_table == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to create global scope\n"
    );

    NoxScopeStack_destroy(ss_ctx);
    NoxDynaArr_free(arr);
    return NOX_BOOL_FALSE;
  }

  if (!NoxScopeStack_push(ss_ctx, global_table)) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to push global scope\n"
    );

    NoxHashTable_free(global_table);
    NoxScopeStack_destroy(ss_ctx);
    NoxDynaArr_free(arr);
    return NOX_BOOL_FALSE;
  }

  NOX_VM_CTX = (NoxObject_vm_context*)
    NOX_MEM_ALLOC(
      sizeof(NoxObject_vm_context)
    );

  if (NOX_VM_CTX == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to allocate vm context\n"
    );

    NoxScopeStack_destroy(ss_ctx);
    NoxDynaArr_free(arr);
    return NOX_BOOL_FALSE;
  }

  NOX_VM_CTX->scope = ss_ctx;
  NOX_VM_CTX->stack = arr;
  NOX_VM_CTX->bcs = bcs;
  NOX_VM_CTX->ip = 0;

  NOX_VM_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "vm context started\n"
  );
  return NOX_BOOL_TRUE;
}


Nox_BooleanType NoxVM_context_destroy(void) {
  if (NOX_VM_CTX == NULL) return NOX_BOOL_TRUE;

  Nox_BooleanType ok = NOX_BOOL_TRUE;

  if (NOX_VM_CTX->scope != NULL &&
      !NoxScopeStack_destroy(NOX_VM_CTX->scope)) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to destroy context scope\n"
    );

    ok = NOX_BOOL_FALSE;
  }

  if (NOX_VM_CTX->stack != NULL &&
      !NoxDynaArr_free(NOX_VM_CTX->stack)) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to destroy context stack\n"
    );

    ok = NOX_BOOL_FALSE;
  }

  NOX_MEM_FREE(NOX_VM_CTX);
  NOX_VM_CTX = NULL;
  return ok;
}