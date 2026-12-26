#include "../structures/vm_structures.h"

#include "vm_aux.h"
#include "vm_control.h"
#include "vm_lifetime.h"

Nox_BooleanType NoxVM_push
(const NoxObject_vm_value* value) {
  NOX_VM_EVALUATE(NOX_BOOL_FALSE);

  if (value == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "value = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (!NoxDynaArr_push(
    NOX_VM_CTX->stack,
    value,
    sizeof(NoxObject_vm_value)
  )) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to push value to stack\n"
    );

    return NOX_BOOL_FALSE; 
  }

  return NOX_BOOL_TRUE;
}



Nox_BooleanType NoxVM_pop(size_t n) {
  NOX_VM_EVALUATE(NOX_BOOL_FALSE);
  if (n == 0) n = 1;

  if (n > NOX_VM_CTX->stack->count) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid n: %zu (n) > %zu (stack count)\n",
      n, NOX_VM_CTX->stack->count
    );

    return NOX_BOOL_FALSE;
  }

  for (; n > 0; n--) {
    if (!NoxDynaArr_remove(
      NOX_VM_CTX->stack,
      NOX_VM_CTX->stack->count - 1
    )) {
      NOX_VM_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "cannot remove value %zu\n",
        NOX_VM_CTX->stack->count - 1
      );

      return NOX_BOOL_FALSE;
    }
  }

  return NOX_BOOL_TRUE;
}



NoxObject_vm_value* NoxVM_stack_peek(size_t offset) {
  NOX_VM_EVALUATE(NULL);

  if (NOX_VM_CTX->stack->count <= offset) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid offset: %zu (offset) <= %zu (stack count)\n",
      offset, NOX_VM_CTX->stack->count
    );

    return NULL;
  }

  size_t index = NOX_VM_CTX->stack->count - 1 - offset;

  NoxObject_vm_value* v = (NoxObject_vm_value*)
    NoxDynaArr_get(NOX_VM_CTX->stack, index);
  if (v == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "value at index %zu = NULL\n",
      index
    );
  }

  return v;
}