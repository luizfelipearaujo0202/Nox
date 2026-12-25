#pragma once

#include "../structures/vm_structures.h"

#include "../aux_files/debug.h"

#include "vm_aux.h"
#include "vm_control.h"

static inline Nox_BooleanType
NoxVM_instr_expression(void) {
  NOX_VM_EVALUATE(NOX_BOOL_FALSE);

  
  return NOX_BOOL_TRUE;
}