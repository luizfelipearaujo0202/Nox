#include "../structures/vm_structures.h"
#include "../structures/bc_structures.h"

#include "vm_aux.h"
#include "vm_control.h"

NoxObject_bc_instr* NoxVM_peek(void) {
  NOX_VM_EVALUATE(NULL);

  NoxObject_bc_instr* instr =
    (NoxObject_bc_instr*)
    NoxDynaArr_get(
      NOX_VM_CTX->stack,
      NOX_VM_CTX->ip
    );

  if (instr == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "instruction %zu = NULL\n",
      NOX_VM_CTX->ip
    );

    return NULL;
  }

  return instr;
}


NoxObject_bc_instr* NoxVM_advance(void) {
  NOX_VM_EVALUATE(NULL);

  if (NOX_VM_CTX->ip + 1 >= NOX_VM_CTX->stack->count) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "cannot advance: %zu (next ip) > %zu (stack count)\n",
      NOX_VM_CTX->ip + 1,
      NOX_VM_CTX->stack->count
    );

    return NULL;
  }

  NOX_VM_CTX->ip++;

  NoxObject_bc_instr* instr = NoxVM_peek();

  if (instr == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: instruction = NULL\n"
    );

    return NULL;
  }

  return instr;
}


Nox_BooleanType NoxVM_match(Nox_BC opcode) {
  NOX_VM_EVALUATE(NOX_BOOL_FALSE);

  NoxObject_bc_instr* i = NoxVM_peek();

  if (i == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: instruction = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (i->opcode == opcode) return NOX_BOOL_TRUE;

  return NOX_BOOL_TRUE;
}