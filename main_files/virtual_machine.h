#pragma once

#include "../structures/vm_structures.h"
#include "../structures/bc_structures.h"
#include "../structures/structures.h"

#include "../virtual_machine/vm_aux.h"
#include "../virtual_machine/vm_manip.h"
#include "../virtual_machine/vm_expr.h"
#include "../virtual_machine/vm_jump.h"

#include "../bc_compiler/bc_aux.h"

static inline Nox_BooleanType
NoxVM_execute(void) {
  NOX_VM_EVALUATE(NOX_BOOL_FALSE);

  // Saves processing
  if (NOX_VM_CTX->bcs == 0) return NOX_BOOL_TRUE;

  while (NOX_VM_CTX->ip < NOX_VM_CTX->bcs->count) {
    NoxObject_bc_instr* instr = NoxVM_peek();

    if (instr == NULL)
      { return NOX_BOOL_FALSE; }

    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_INFO,
      "instruction pointer: %zu\n",
      NOX_VM_CTX->ip
    );

    Nox_BooleanType res = NOX_BOOL_FALSE;

    switch (instr->opcode) {
      case NOX_BC_PUSH:
        res = NoxVM_instr_push();
        break;

      case NOX_BC_STORE:
        res = NoxVM_instr_store();
        break;

      case NOX_BC_LOAD:
        res = NoxVM_instr_load();
        break;

      // ARITHMETIC
      case NOX_BC_NEG:
      case NOX_BC_ADD:
      case NOX_BC_SUB:
      case NOX_BC_MUL:
      case NOX_BC_DIV:
      case NOX_BC_MOD:

      // COMPARISON
      case NOX_BC_EQ:
      case NOX_BC_NEQ:
      case NOX_BC_GT:
      case NOX_BC_GTE:
      case NOX_BC_LT:
      case NOX_BC_LTE:

      // LOGICAL
      case NOX_BC_NOT:
        res = NoxVM_instr_expression();
        break;


      // JUMP
      case NOX_BC_JUMP_IF_FALSE:
      case NOX_BC_JUMP_IF_TRUE:
      case NOX_BC_JUMP:
        res = NoxVM_instr_jump();
        break;

      default: {
        NOX_VM_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "bytecode not implemented: %s\n",
          NoxDebug_bc_opcode_name(instr->opcode)
        );
        return NOX_BOOL_FALSE;
      }
    }

    if (!res)
      { return NOX_BOOL_FALSE; }

    NoxDebug_show_vm_stack(NOX_VM_CTX);
  }

  return NOX_BOOL_TRUE;
}