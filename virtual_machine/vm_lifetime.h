#pragma once

#include "../structures/vm_structures.h"

#include "../aux_files/dynamic_array.h"

#include "../var/var_scope.h"

extern NoxObject_vm_context* NOX_VM_CTX;

Nox_BooleanType NoxVM_context_init(NoxObject_dynamic_array* bcs);
Nox_BooleanType NoxVM_context_destroy(void);