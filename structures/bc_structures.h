#pragma once

#include "structures.h"
#include "../var/var.h"

#include "../aux_files/dynamic_array.h"
#include "../aux_files/globals.h"

#include <string.h>

typedef enum {
  // STACK CONTROL
  NOX_BC_PUSH,
  NOX_BC_POP,

  // ARITHMETIC
  NOX_BC_ADD,
  NOX_BC_SUB,
  NOX_BC_MUL,
  NOX_BC_DIV,
  NOX_BC_MOD,
  NOX_BC_NEG,

  // COMPARISON
  NOX_BC_EQ,  // equal
  NOX_BC_NEQ, // not equal
  NOX_BC_GT,  // greather than
  NOX_BC_GTE, // greater or equal
  NOX_BC_LT,  // less than
  NOX_BC_LTE, // less or equal

  // LOGIC
  NOX_BC_NOT,
  // AND and OR turn into JUMP instructions

  // VARIABLES
  NOX_BC_LOAD,
  NOX_BC_STORE,
  NOX_BC_DECL,   // declare
  NOX_BC_EXPL_T, // explicit type set

  // MODIFIERS
  NOX_BC_CONST,  // constant set

  // FLOW CONTROL
  NOX_BC_JUMP,
  NOX_BC_JUMP_IF_TRUE,
  NOX_BC_JUMP_IF_FALSE
} Nox_BC;

typedef enum {
  NOX_BC_OPERAND_UNUSED,

  NOX_BC_OPERAND_IDENTIFIER,

  NOX_BC_OPERAND_INTEGER,
  NOX_BC_OPERAND_FLOATING,
  NOX_BC_OPERAND_STRING,
  NOX_BC_OPERAND_BOOL,
  NOX_BC_OPERAND_NULL,
  NOX_BC_OPERAND_NONE,

  NOX_BC_OPERAND_JUMP
} Nox_BCOperandType;

typedef enum {
  NOX_BC_ACCESS_READ,
  NOX_BC_ACCESS_WRITE
} Nox_BCAccess;

typedef struct {
  Nox_BooleanType unused;
  Nox_BCOperandType type;

  union {

    const char* identifier;

    struct {
      const char* identifier;
      Nox_ValueType declared_type;
    } explicit_t;

    struct { long value; } integer;
    struct { double value; } floating;
    struct { const char* value; } string;
    struct { Nox_BooleanType value; } boolean;
    struct { Nox_BooleanType value; } null;
    struct { Nox_BooleanType value; } none;
    struct { size_t index; } jump;

    unsigned char unused;

  } data;
} NoxObject_bc_operand;

typedef struct {
  Nox_BC opcode;
  NoxObject_bc_operand first;
  NoxObject_bc_operand second;  
} NoxObject_bc_instr;


typedef struct {
  char* identifier;

  Nox_ValueType value;

  Nox_BooleanType is_constant;
  Nox_BooleanType is_initialized;
} NoxObject_bc_symbol;


typedef enum {
    NOX_BC_JUMP_BREAK = 1 << 0,
    NOX_BC_JUMP_CONTINUE = 1 << 1,
    NOX_BC_JUMP_COND = 1 << 2
} Nox_BC_JumpType;

typedef struct {
    size_t handle;
    Nox_BC_JumpType type;
} NoxObject_bc_jump;

typedef struct {
  size_t condition_start;
  NoxObject_dynamic_array* handles; // jump array
} NoxObject_bc_jump_context;


typedef struct {
  NoxObject_dynamic_array* data; // Instructions array
  NoxObject_dynamic_array* symbols; // symbols array

  NoxObject_dynamic_array* jump_stack; // jump ctx array
} NoxObject_bc_context;


static inline const char*
  NoxBCCompiler_get_function_name
  (const char* name) {
  const char* prefix = "NoxBCCompiler_";
  size_t prefix_len = strlen(prefix);

  if (strncmp(name, prefix, prefix_len) == 0) 
    { return name + prefix_len; }
  return name;
}

#define NOX_BCCOMPILER_DEBUG_LOG(level, ...) \
do { \
  NOX_DEBUG_LOG(level, "BCCOMPILER", \
    NoxBCCompiler_get_function_name(__func__), \
    __VA_ARGS__ \
  ); \
} while (0)
