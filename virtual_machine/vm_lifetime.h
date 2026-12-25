#pragma once

#include "../structures/vm_structures.h"
#include "../var/var_scope.h"

extern NoxObject_vm_context* NOX_VM_CTX;

Nox_BooleanType NoxVM_context_init(void);
Nox_BooleanType NoxVM_context_destroy(void);