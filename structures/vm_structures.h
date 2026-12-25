#pragma once

#include "structures.h"
#include "var_structures.h"

#include "../var/var_scope.h"

#include "../aux_files/dynamic_array.h"
#include "../aux_files/globals.h"

#define NOX_VM_DEBUG_LOG(level, ...) \
do { \
  NOX_DEBUG_LOG(level, "VM", \
    __func__ + 6, \
    __VA_ARGS__ \
  ); \
} while (0)


typedef struct {
    Nox_ValueType type;

    union {
        long integer;
        double floating;
        char* string;
        Nox_BooleanType boolean;
    } data;
} NoxObject_vm_value;


typedef struct {
  NoxObject_scope_stack_context* scope; // scope stack
  NoxObject_dynamic_array* stack; // value stack

  size_t ip; // instruction pointer
} NoxObject_vm_context;