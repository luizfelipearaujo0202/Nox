#include "../structures/vm_structures.h"
#include "../structures/bc_structures.h"

#include "vm_aux.h"
#include "vm_control.h"

NoxObject_bc_instr* NoxVM_peek(void) {
  NOX_VM_EVALUATE(NULL);

  NoxObject_bc_instr* instr =
    (NoxObject_bc_instr*)
    NoxDynaArr_get(
      NOX_VM_CTX->bcs,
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


Nox_BooleanType NoxVM_advance(void) {
  NOX_VM_EVALUATE(NOX_BOOL_FALSE);

  if (NOX_VM_CTX->ip >= NOX_VM_CTX->bcs->count) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "cannot advance beyond bytecode end\n"
    );

    return NOX_BOOL_FALSE;
  }

  NOX_VM_CTX->ip++;

  return NOX_BOOL_TRUE;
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

  return NOX_BOOL_FALSE;
}