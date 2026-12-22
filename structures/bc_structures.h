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
  NOX_BC_AND,
  NOX_BC_OR,

  // VARIABLES
  NOX_BC_LOAD,
  NOX_BC_STORE,
  NOX_BC_DECL,
  NOX_BC_EXPL_T, // explicit type set

  // FLOW CONTROL
  NOX_BC_JUMP,
  NOX_BC_JUMP_IF_FALSE
} Nox_ByteCode;

typedef enum {
  NOX_BC_OPERAND_UNUSED,

  NOX_BC_OPERAND_DECL,
  NOX_BC_OPERAND_STORE,
  NOX_BC_OPERAND_EXPL_T,
  NOX_BC_OPERAND_LOAD,

  NOX_BC_OPERAND_INTEGER,
  NOX_BC_OPERAND_FLOATING,
  NOX_BC_OPERAND_STRING,
  NOX_BC_OPERAND_BOOL,
  NOX_BC_OPERAND_NULL,
  NOX_BC_OPERAND_NONE,

  NOX_BC_OPERAND_JUMP
} Nox_ByteCodeOperandType;

typedef struct {
  Nox_ByteCodeOperandType type;

  union {

    struct {
      const char* identifier;
    } var_name;

    struct {
      const char* identifier;
      Nox_BooleanType explicit_type;
      Nox_ValueType declared_type;
    } explicit_t;

    struct { long value; } integer;
    struct { double value; } floating;
    struct { const char* value; } string;
    struct { Nox_BooleanType value; } boolean;
    struct { Nox_BooleanType value; } null;
    struct { Nox_BooleanType value; } none;
    struct { size_t address; } jump;

    struct { unsigned char unused; } unused;

  } data;
} NoxObject_bytecode_operand;

typedef struct {
  Nox_ByteCode opcode;
  NoxObject_bytecode_operand first;
  NoxObject_bytecode_operand second;  
} NoxObject_bytecode_instr;

typedef struct {
  NoxObject_dynamic_array* data;
} NoxObject_bytecode_context;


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
  NOX_DEBUG_LOG(level, "BCCompiler", \
    NoxBCCompiler_get_function_name(__func__), \
    __VA_ARGS__ \
  ); \
} while (0)
