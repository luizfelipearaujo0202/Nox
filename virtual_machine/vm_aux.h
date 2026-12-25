#pragma once

#include "../structures/structures.h"
#include "../structures/vm_structures.h"
#include "../structures/bc_structures.h"

#include "../var/var_scope.h"

#include "../aux_files/dynamic_array.h"

extern NoxObject_vm_context* NOX_VM_CTX;

static inline Nox_BooleanType
NoxVM_is_valid() {
  if (NOX_VM_CTX == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "context = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (NOX_VM_CTX->scope == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "context scope = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (!NoxScopeStack_is_valid(NOX_VM_CTX->scope)) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid context scope\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (NOX_VM_CTX->bcs == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "context bytecode array = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (!NoxDynaArr_is_valid(NOX_VM_CTX->bcs)) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid context bytecode array\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (NOX_VM_CTX->stack == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "context stack = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (!NoxDynaArr_is_valid(NOX_VM_CTX->stack)) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid context stack\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (NOX_VM_CTX->bcs->count > 0 &&
      NOX_VM_CTX->ip > NOX_VM_CTX->bcs->count) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid ip: %zu (ip) > %zu (bytecode count)\n",
      NOX_VM_CTX->ip,
      NOX_VM_CTX->bcs->count
    );

    return NOX_BOOL_FALSE;
  }

  return NOX_BOOL_TRUE;
}

#define NOX_VM_EVALUATE(value) \
do { \
  if (!NoxVM_is_valid()) { \
    NOX_VM_DEBUG_LOG( \
      NOX_DEBUG_FATAL, \
      "propagation: invalid context\n" \
    ); \
    return (value); \
  } \
} while (0)
