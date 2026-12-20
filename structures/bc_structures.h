#pragma once

#include "structures.h"
#include "../var/var.h"

#include "../dynamic_array.h"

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
  NOX_BC_LT,  // less than

  // LOGIC
  NOX_BC_NOT,
  NOX_BC_AND,
  NOX_BC_OR,

  // VARIABLES
  NOX_BC_LOAD,
  NOX_BC_STORE,

  // FLOW CONTROL
  NOX_BC_JUMP,
  NOX_BC_JUMP_IF_FALSE
} Nox_ByteCode;

typedef enum {
  NOX_BC_OPERAND_STORE,
  NOX_BC_OPERAND_LOAD,
  NOX_BC_OPERAND_INTEGER,
  NOX_BC_OPERAND_FLOATING,
  NOX_BC_OPERAND_STRING,
  NOX_BC_OPERAND_JUMP
} Nox_ByteCodeOperandType;

typedef struct {
  Nox_ByteCodeOperandType type;

  union {

    struct {
      const char* identifier;
      Nox_BooleanType explicit_type;
      Nox_ValueType declared_type;
    } store;

    struct {
      const char* identifier;
    } load;

    struct { int value; } integer;
    struct { float value; } floating;
    struct { const char* value; } string;
    struct { size_t address; } jump;

  } data;
} NoxObject_bytecode_operand;

typedef struct {
  Nox_ByteCode opcode;
  NoxObject_bytecode_operand first;
  NoxObject_bytecode_operand second;  
} NoxObject_bytecode_instruction;

typedef struct {
  NoxObject_dynamic_array* data;
} NoxObject_bytecode_context;