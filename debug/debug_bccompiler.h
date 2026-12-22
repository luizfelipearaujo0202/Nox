#pragma once

#include "../structures/bc_structures.h"
#include "debug_exec.h"

static inline const char*
NoxDebug_bytecode_opcode_name(Nox_ByteCode opcode) {
  switch (opcode) {
    case NOX_BC_PUSH:           return "PUSH";
    case NOX_BC_POP:            return "POP";

    case NOX_BC_ADD:            return "ADD";
    case NOX_BC_SUB:            return "SUB";
    case NOX_BC_MUL:            return "MUL";
    case NOX_BC_DIV:            return "DIV";
    case NOX_BC_MOD:            return "MOD";
    case NOX_BC_NEG:            return "NEG";

    case NOX_BC_EQ:             return "EQ";
    case NOX_BC_NEQ:            return "NEQ";
    case NOX_BC_GT:             return "GT";
    case NOX_BC_GTE:            return "GTE";
    case NOX_BC_LT:             return "LT";
    case NOX_BC_LTE:            return "LTE";

    case NOX_BC_NOT:            return "NOT";
    case NOX_BC_AND:            return "AND";
    case NOX_BC_OR:             return "OR";

    case NOX_BC_LOAD:           return "LOAD";
    case NOX_BC_STORE:          return "STORE";
    case NOX_BC_DECL:           return "DECL";
    case NOX_BC_EXPL_T:         return "EXPL_T";

    case NOX_BC_JUMP:           return "JUMP";
    case NOX_BC_JUMP_IF_FALSE:  return "JUMP_IF_FALSE";

    default: return "UNKNOWN_OPCODE";
  }
}

static inline const char*
NoxDebug_bytecode_operand_type_name(
  Nox_ByteCodeOperandType type
) {
  switch (type) {
    case NOX_BC_OPERAND_UNUSED:   return "UNUSED";

    case NOX_BC_OPERAND_DECL:     return "DECL";
    case NOX_BC_OPERAND_STORE:    return "STORE";
    case NOX_BC_OPERAND_EXPL_T:   return "EXPL_T";
    case NOX_BC_OPERAND_LOAD:     return "LOAD";

    case NOX_BC_OPERAND_INTEGER:  return "INTEGER";
    case NOX_BC_OPERAND_FLOATING: return "FLOATING";
    case NOX_BC_OPERAND_STRING:   return "STRING";
    case NOX_BC_OPERAND_BOOL:     return "BOOL";
    case NOX_BC_OPERAND_NULL:     return "NULL";
    case NOX_BC_OPERAND_NONE:     return "NONE";

    case NOX_BC_OPERAND_JUMP:     return "JUMP";

    default: return "UNKNOWN_OPERAND";
  }
}

static inline void
NoxDebug_show_bytecode_operand_compact(
  char* buffer,
  size_t size,
  const NoxObject_bytecode_operand* operand
) {
  if (operand == NULL) {
    snprintf(buffer, size, "?");
    return;
  }

  switch (operand->type) {
    case NOX_BC_OPERAND_INTEGER:
      snprintf(buffer, size, "%ld", operand->data.integer.value);
      break;
    case NOX_BC_OPERAND_FLOATING:
      snprintf(buffer, size, "%.6g", operand->data.floating.value);
      break;
    case NOX_BC_OPERAND_STRING:
      snprintf(buffer, size, "\"%s\"",
        operand->data.string.value
          ? operand->data.string.value : "(null)");
      break;
    case NOX_BC_OPERAND_BOOL:
      snprintf(buffer, size, "%s",
        operand->data.boolean.value ? "true" : "false");
      break;
    case NOX_BC_OPERAND_NULL:
      snprintf(buffer, size, "null");
      break;
    default:
      snprintf(buffer, size, "%s",
        NoxDebug_bytecode_operand_type_name(operand->type));
      break;
  }
}

static inline void
NoxDebug_show_bytecode_instr_compact(
  const char* caller,
  size_t index,
  const NoxObject_bytecode_instr* instr
) {
  char buffer[256];
  char operand[128];

  if (instr == NULL) {
    snprintf(buffer, sizeof(buffer), "[%zu] <null>", index);
    NOX_DEBUG_LOG(NOX_DEBUG_DRAW, "DEBUG", caller, "%s\n", buffer);
    return;
  }

  const char* op = NoxDebug_bytecode_opcode_name(instr->opcode);

  /* Operandos comuns: nome de variável, tipo explícito e jump. */
  switch (instr->opcode) {
    case NOX_BC_DECL:
    case NOX_BC_LOAD:
    case NOX_BC_STORE:
      snprintf(buffer, sizeof(buffer), "[%zu] %s \"%s\"",
        index, op,
        instr->first.data.var_name.identifier
          ? instr->first.data.var_name.identifier : "(null)");
      NOX_DEBUG_LOG(NOX_DEBUG_DRAW, "DEBUG", caller, "%s\n", buffer);
      return;

    case NOX_BC_EXPL_T:
      snprintf(buffer, sizeof(buffer), "[%zu] %s \"%s\" %s",
        index, op,
        instr->first.data.explicit_t.identifier,
        NoxDebug_value_type_name(
          instr->first.data.explicit_t.declared_type));
      NOX_DEBUG_LOG(NOX_DEBUG_DRAW, "DEBUG", caller, "%s\n", buffer);
      return;

    case NOX_BC_JUMP:
    case NOX_BC_JUMP_IF_FALSE:
      snprintf(buffer, sizeof(buffer), "[%zu] %s %zu",
        index, op, instr->first.data.jump.address);
      NOX_DEBUG_LOG(NOX_DEBUG_DRAW, "DEBUG", caller, "%s\n", buffer);
      return;

    default:
      break;
  }

  /* PUSH e demais: pega o primeiro operando que não seja UNUSED/NONE. */
  NoxDebug_show_bytecode_operand_compact(
    operand, sizeof(operand), &instr->first);

  if (instr->first.type == NOX_BC_OPERAND_UNUSED ||
      instr->first.type == NOX_BC_OPERAND_NONE) {
    NoxDebug_show_bytecode_operand_compact(
      operand, sizeof(operand), &instr->second);
  }

  if (instr->first.type == NOX_BC_OPERAND_UNUSED ||
      instr->first.type == NOX_BC_OPERAND_NONE) {
    if (instr->second.type == NOX_BC_OPERAND_UNUSED ||
        instr->second.type == NOX_BC_OPERAND_NONE) {
      snprintf(buffer, sizeof(buffer), "[%zu] %s", index, op);
    }
  } else {
    snprintf(buffer, sizeof(buffer), "[%zu] %s %s",
      index, op, operand);
  }
  NOX_DEBUG_LOG(NOX_DEBUG_DRAW, "DEBUG", caller, "%s\n", buffer);
}

static inline void
NoxDebug_show_bytecode(const NoxObject_bytecode_context* ctx) {
  const char* fn = "NoxDebug_show_bytecode";
  char buffer[256];

  NOX_DEBUG_LOG(NOX_DEBUG_DRAW, "DEBUG", fn,
    "============= BYTECODE =============\n");

  if (ctx == NULL || ctx->data == NULL) {
    NOX_DEBUG_LOG(NOX_DEBUG_DRAW, "DEBUG", fn,
      "<contexto inválido>\n");
    NOX_DEBUG_LOG(NOX_DEBUG_DRAW, "DEBUG", fn,
      "====================================\n");
    return;
  }

  snprintf(buffer, sizeof(buffer), "Quantidade de instruções: %zu\n",
    ctx->data->count);
  NOX_DEBUG_LOG(NOX_DEBUG_DRAW, "DEBUG", fn, "%s", buffer);

  for (size_t i = 0; i < ctx->data->count; i++) {
    NoxObject_bytecode_instr* instr =
      (NoxObject_bytecode_instr*)NoxDynaArr_get(ctx->data, i);
    NoxDebug_show_bytecode_instr_compact(fn, i, instr);
  }

  NOX_DEBUG_LOG(NOX_DEBUG_DRAW, "DEBUG", fn,
    "====================================\n");
}
