#pragma once

#include "../structures/vm_structures.h"
#include "../structures/var_structures.h"

#include "../aux_files/debug.h"

#include "../var/var.h"
#include "../var/var_scope.h"
#include "../var/var_table.h"

#include "vm_aux.h"
#include "vm_control.h"
#include "vm_lifetime.h"

static inline Nox_BooleanType
NoxVM_instr_push() {
  NOX_VM_EVALUATE(NOX_BOOL_FALSE);

  NoxObject_bc_instr* instr = NoxVM_peek();

  if (instr == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: instruction = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  NOX_VM_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "opcode=%s | first unused=%s",
    NoxDebug_bc_opcode_name(instr->opcode),
    instr->first.unused ? "true" : "false"
  );

  if (!NoxVM_match(NOX_BC_PUSH)) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "opcode %s not compatible with called function\n",
      NoxDebug_bc_opcode_name(instr->opcode)
    );

    NOX_DEBUG_LOG(NOX_DEBUG_INFO, "", "", "\n");

    return NOX_BOOL_FALSE;
  }

  if (instr->first.unused) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "instruction first argument unused\n"
    );

    NOX_DEBUG_LOG(NOX_DEBUG_INFO, "", "", "\n");
    return NOX_BOOL_FALSE;
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO, "", "",
    " | first type: %s\n",
    NoxDebug_bc_operand_type_name(instr->first.type)
  );

  // push operation
  NoxObject_vm_value v;

  switch (instr->first.type) {
    case NOX_BC_OPERAND_BOOL: {
      v.type = NOX_BOOL_VALUE;
      v.data.boolean = instr->first.data.boolean.value;
    } break;

    case NOX_BC_OPERAND_INTEGER: {
      v.type = NOX_INT_VALUE;
      v.data.integer = instr->first.data.integer.value;
    } break;

    case NOX_BC_OPERAND_FLOATING: {
      v.type = NOX_FLOAT_VALUE;
      v.data.floating = instr->first.data.floating.value;
    } break;

    case NOX_BC_OPERAND_STRING: {
      v.type = NOX_STRING_VALUE;
      // copies only the pointer because
      // value push deep-copy it
      v.data.string = instr->first.data.string.value;
    } break;

    case NOX_BC_OPERAND_NULL: {
      v.type = NOX_NULL_VALUE;
      v.data.null = NOX_BOOL_TRUE;
    } break;

    default: {
      NOX_VM_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "incompatible operand: %s\n",
        NoxDebug_bc_operand_type_name(instr->first.type)
      );

      return NOX_BOOL_FALSE;
    }
  }

  if (!NoxVM_push(&v)) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: failed to push value\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxVM_advance();
  return NOX_BOOL_TRUE;
}



static inline Nox_BooleanType
NoxVM_instr_store() {
  NOX_VM_EVALUATE(NOX_BOOL_FALSE);

  NoxObject_bc_instr* instr = NoxVM_peek();

  if (instr == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: instruction = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  NOX_VM_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "opcode=%s | first unused=%s",
    NoxDebug_bc_opcode_name(instr->opcode),
    instr->first.unused ? "true" : "false"
  );

  if (!NoxVM_match(NOX_BC_STORE)) {
    NOX_DEBUG_LOG(NOX_DEBUG_INFO, "", "", "\n");

    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "opcode %s not compatible with called function\n",
      NoxDebug_bc_opcode_name(instr->opcode)
    );
    return NOX_BOOL_FALSE;
  }

  if (instr->first.unused) {
    NOX_DEBUG_LOG(NOX_DEBUG_INFO, "", "", "\n");

    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "instruction first argument unused\n"
    );
    return NOX_BOOL_FALSE;
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO, "", "",
    " | first type: %s",
    NoxDebug_bc_operand_type_name(instr->first.type)
  );

  if (instr->first.type != NOX_BC_OPERAND_IDENTIFIER) {
    NOX_DEBUG_LOG(NOX_DEBUG_INFO, "", "", "\n");

    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "instruction first argument type != IDENTIFIER\n"
    );
    return NOX_BOOL_FALSE;
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO, "", "",
    " | identifier: %s\n",
    instr->first.data.identifier == NULL
    ? "(null)" : instr->first.data.identifier
  );

  if (instr->first.data.identifier == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "identifier = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  // store operation
  NoxObject_hash_table* top =
    NoxScopeStack_top(NOX_VM_CTX->scope);

  if (top == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: failed to get scope top\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxObject_vm_value* value = NoxVM_stack_peek(0);

  if (value == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "value = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxLangObject_var_value_data var_v_data;
  switch (value->type) {
    case NOX_INT_VALUE: 
      var_v_data.v_int = value->data.integer;
      break;

    case NOX_FLOAT_VALUE:
      var_v_data.v_float = value->data.floating;
      break;

    case NOX_BOOL_VALUE:
      var_v_data.v_bool = value->data.boolean;
      break;

    case NOX_STRING_VALUE:  
      var_v_data.v_string = (char*)value->data.string;
      break;

    case NOX_NULL_VALUE:
      var_v_data.v_null = value->data.null;
      break;

    default: {
      NOX_VM_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "type %s not compatible\n",
        NoxDebug_value_type_name(value->type)
      );

      return NOX_BOOL_FALSE;
    }
  }

  NoxLangObject_var_value* var_value =
    NoxLang_var_value_create(
      value->type,
      var_v_data
    );

  if (var_value == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to create variable value\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxLangObject_variable* var =
    NoxLang_var_create(
      instr->first.data.identifier,
      var_value,
      NOX_BOOL_FALSE,
      NOX_NONE_VALUE,
      NULL
    );

  if (var == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to create variable\n"
    );

    NoxLang_var_value_release(var_value);
    return NOX_BOOL_FALSE;
  }

  if (!NoxHashTable_insert(top, var)) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to store variable '%s'\n",
      instr->first.data.identifier
    );

    NoxLang_var_free_single(var);
    return NOX_BOOL_FALSE;
  }

  NoxLang_var_free_single(var);
  NoxLang_var_value_release(var_value);

  if (!NoxVM_pop(1)) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to pop 1 instruction\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxVM_advance();

  return NOX_BOOL_TRUE;
}



static inline Nox_BooleanType
NoxVM_instr_load() {
  NOX_VM_EVALUATE(NOX_BOOL_FALSE);

  NoxObject_bc_instr* instr = NoxVM_peek();

  if (instr == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: instruction = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  NOX_VM_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "opcode=%s | first unused=%s",
    NoxDebug_bc_opcode_name(instr->opcode),
    instr->first.unused ? "true" : "false"
  );

  if (!NoxVM_match(NOX_BC_LOAD)) {
    NOX_DEBUG_LOG(NOX_DEBUG_INFO, "", "", "\n");

    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "opcode %s not compatible with called function\n",
      NoxDebug_bc_opcode_name(instr->opcode)
    );

    return NOX_BOOL_FALSE;
  }

  if (instr->first.unused) {
    NOX_DEBUG_LOG(NOX_DEBUG_INFO, "", "", "\n");

    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "instruction first argument unused\n"
    );

    return NOX_BOOL_FALSE;
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO, "", "",
    " | first type: %s",
    NoxDebug_bc_operand_type_name(instr->first.type)
  );

  if (instr->first.type != NOX_BC_OPERAND_IDENTIFIER) {
    NOX_DEBUG_LOG(NOX_DEBUG_INFO, "", "", "\n");

    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "instruction first argument type != IDENTIFIER\n"
    );

    return NOX_BOOL_FALSE;
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO, "", "",
    " | identifier: %s\n",
    instr->first.data.identifier == NULL
    ? "(null)" : instr->first.data.identifier
  );

  if (instr->first.data.identifier == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "identifier = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  // load operation
  NoxObject_hash_table* top =
    NoxScopeStack_top(NOX_VM_CTX->scope);

  if (top == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to get scope top\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxLangObject_variable* var =
    NoxHashTable_get(top, instr->first.data.identifier);

  if (var == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "var = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxObject_vm_value v;
  v.type = var->value->type;

  switch (var->value->type) {
    case NOX_INT_VALUE: 
      v.data.integer = var->value->data.v_int;
      break;

    case NOX_FLOAT_VALUE:
      v.data.floating = var->value->data.v_float;
      break;

    case NOX_BOOL_VALUE:
      v.data.boolean = var->value->data.v_bool;
      break;

    case NOX_STRING_VALUE:  
      v.data.string = var->value->data.v_string;
      break;

    case NOX_NULL_VALUE:
      v.data.null = var->value->data.v_null;
      break;

    default: {
      NOX_VM_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "type %s not compatible\n",
        NoxDebug_value_type_name(var->value->type)
      );

      return NOX_BOOL_FALSE;
    }
  }

  if (!NoxVM_push(&v)) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: failed to push value to stack\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxVM_advance();
  return NOX_BOOL_TRUE;
}