#pragma once

#include "../structures/vm_structures.h"

#include "../aux_files/debug.h"

#include "vm_aux.h"
#include "vm_control.h"

static inline Nox_BooleanType
NoxVM_instr_jump_if
(NoxObject_bc_instr* instr) {
  NOX_VM_EVALUATE(NOX_BOOL_FALSE);

  if (instr == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "instr = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  NOX_VM_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "opcode=%s | first unused=%s",
    NoxDebug_bc_opcode_name(instr->opcode),
    instr->first.unused ? "true" : "false"
  );

  if (instr->first.unused) {
    NOX_DEBUG_LOG(NOX_DEBUG_INFO, "", "", "\n");

    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "instruction's first operand unused\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (instr->first.type != NOX_BC_OPERAND_JUMP) {
    NOX_DEBUG_LOG(NOX_DEBUG_INFO, "", "", "\n");

    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "instruction's first operand type != JUMP\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (instr->first.data.jump.index > NOX_VM_CTX->bcs->count) {
    NOX_DEBUG_LOG(NOX_DEBUG_INFO, "", "", "\n");

    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid jump index: %zu (jump index) > %zu (bytecode count)\n",
      instr->first.data.jump.index,
      NOX_VM_CTX->bcs->count
    );

    return NOX_BOOL_FALSE;
  }

  NoxObject_vm_value* value = NoxVM_stack_peek(0);

  if (value == NULL) {
    NOX_DEBUG_LOG(NOX_DEBUG_INFO, "", "", "\n");

    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "value = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (value->type != NOX_BOOL_VALUE) {
    NOX_DEBUG_LOG(NOX_DEBUG_INFO, "", "", "\n");

    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "value type != bool\n"
    );

    return NOX_BOOL_FALSE;
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO, 
    "", "", " | jump=%s | index=%zu\n",
    !value->data.boolean ? "true" : "false",
    instr->first.data.jump.index
  );

  // Jump if false
  if (value->data.boolean) 
    { NoxVM_advance(); }
  else 
    { NOX_VM_CTX->ip = instr->first.data.jump.index; }

  if (!NoxVM_pop(1)) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to pop 1 value\n"
    );

    return NOX_BOOL_FALSE;
  }

  return NOX_BOOL_TRUE;
}



static inline Nox_BooleanType
NoxVM_instr_jump_it
(NoxObject_bc_instr* instr) {
  NOX_VM_EVALUATE(NOX_BOOL_FALSE);

  if (instr == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "instr = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  NOX_VM_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "opcode=%s | first unused=%s",
    NoxDebug_bc_opcode_name(instr->opcode),
    instr->first.unused ? "true" : "false"
  );

  if (instr->first.unused) {
    NOX_DEBUG_LOG(NOX_DEBUG_INFO, "", "", "\n");

    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "instruction's first operand unused\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (instr->first.type != NOX_BC_OPERAND_JUMP) {
    NOX_DEBUG_LOG(NOX_DEBUG_INFO, "", "", "\n");

    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "instruction's first operand type != JUMP\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (instr->first.data.jump.index > NOX_VM_CTX->bcs->count) {
    NOX_DEBUG_LOG(NOX_DEBUG_INFO, "", "", "\n");

    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid jump index: %zu (jump index) > %zu (bytecode count)\n",
      instr->first.data.jump.index,
      NOX_VM_CTX->bcs->count
    );

    return NOX_BOOL_FALSE;
  }

  NoxObject_vm_value* value = NoxVM_stack_peek(0);

  if (value == NULL) {
    NOX_DEBUG_LOG(NOX_DEBUG_INFO, "", "", "\n");

    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "value = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (value->type != NOX_BOOL_VALUE) {
    NOX_DEBUG_LOG(NOX_DEBUG_INFO, "", "", "\n");

    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "value type != bool\n"
    );

    return NOX_BOOL_FALSE;
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO, 
    "", "", " | jump=%s | index=%zu\n",
    value->data.boolean ? "true" : "false",
    instr->first.data.jump.index
  );

  // Jump if true
  if (!value->data.boolean) 
    { NoxVM_advance(); }
  else 
    { NOX_VM_CTX->ip = instr->first.data.jump.index; }

  if (!NoxVM_pop(1)) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to pop 1 value\n"
    );

    return NOX_BOOL_FALSE;
  }

  return NOX_BOOL_TRUE;
}



static inline Nox_BooleanType
NoxVM_instr_jump() {
  NOX_VM_EVALUATE(NOX_BOOL_FALSE);

  NoxObject_bc_instr* instr = NoxVM_peek();

  if (instr == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "instr = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (instr->opcode == NOX_BC_JUMP_IF_FALSE)
  { return NoxVM_instr_jump_if(instr); }
  else if (instr->opcode == NOX_BC_JUMP_IF_TRUE)
  { return NoxVM_instr_jump_it(instr); }

  NOX_VM_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "opcode=%s | first unused=%s",
    NoxDebug_bc_opcode_name(instr->opcode),
    instr->first.unused ? "true" : "false"
  );

  if (instr->first.unused) {
    NOX_DEBUG_LOG(NOX_DEBUG_INFO, "", "", "\n");

    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "instruction's first operand unused\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (instr->first.type != NOX_BC_OPERAND_JUMP) {
    NOX_DEBUG_LOG(NOX_DEBUG_INFO, "", "", "\n");

    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "instruction's first operand type != JUMP\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (instr->first.data.jump.index > NOX_VM_CTX->bcs->count) {
    NOX_DEBUG_LOG(NOX_DEBUG_INFO, "", "", "\n");

    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid jump index: %zu (jump index) > %zu (bytecode count)\n",
      instr->first.data.jump.index,
      NOX_VM_CTX->bcs->count
    );

    return NOX_BOOL_FALSE;
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO, 
    "", "", " | index=%zu\n",
    instr->first.data.jump.index
  );

  NOX_VM_CTX->ip = instr->first.data.jump.index;

  return NOX_BOOL_TRUE;
}