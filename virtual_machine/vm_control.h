#pragma once

#include "../structures/structures.h"
#include "../structures/bc_structures.h"
#include "../structures/vm_structures.h"

#include <stddef.h>

/* Auxiliar control functions */
NoxObject_bc_instr* NoxVM_peek(void);
NoxObject_bc_instr* NoxVM_advance(void);
Nox_BooleanType NoxVM_match(Nox_BC opcode);

Nox_BooleanType NoxVM_push(const NoxObject_vm_value* value);
Nox_BooleanType NoxVM_pop(size_t n);
NoxObject_vm_value* NoxVM_stack_peek(size_t offset);