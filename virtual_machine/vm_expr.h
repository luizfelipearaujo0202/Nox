#pragma once

#include "../structures/vm_structures.h"

#include "../aux_files/debug.h"

#include "vm_aux.h"
#include "vm_control.h"

#include <math.h>

/*=============== AUXILIAR FUNCTIONS ===============*/

typedef Nox_BooleanType (*NoxVM_cmp_fn)(int);

static Nox_BooleanType NoxVM_cmp_eq(int cmp)  { return (Nox_BooleanType)(cmp == 0); }
static Nox_BooleanType NoxVM_cmp_neq(int cmp) { return (Nox_BooleanType)(cmp != 0); }
static Nox_BooleanType NoxVM_cmp_gt(int cmp)  { return (Nox_BooleanType)(cmp > 0); }
static Nox_BooleanType NoxVM_cmp_gte(int cmp) { return (Nox_BooleanType)(cmp >= 0); }
static Nox_BooleanType NoxVM_cmp_lt(int cmp)  { return (Nox_BooleanType)(cmp < 0); }
static Nox_BooleanType NoxVM_cmp_lte(int cmp) { return (Nox_BooleanType)(cmp <= 0); }

static int NoxVM_cmp_values(
  NoxObject_vm_value* x1, NoxObject_vm_value* x2
) {
  int cmp = 0;

  if (
    (
      x1->type == NOX_INT_VALUE
      ? x1->data.integer
      : x1->data.floating
    ) > (
      x2->type == NOX_INT_VALUE
      ? x2->data.integer
      : x2->data.floating
    )
  ) cmp = 1;

  else if(
    (
      x1->type == NOX_INT_VALUE
      ? x1->data.integer
      : x1->data.floating
    ) < (
      x2->type == NOX_INT_VALUE
      ? x2->data.integer
      : x2->data.floating
    )
  ) cmp = -1;

  return cmp;
}


static inline Nox_BooleanType
NoxVM_instr_expr_arithmetic
  (NoxObject_bc_instr* instr) {
  NOX_VM_EVALUATE(NOX_BOOL_FALSE);

  if (instr == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "instruction = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxObject_vm_value* value2 =
    NoxVM_stack_peek(0);

  if (value2 == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: cannot get value 2\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (value2->type != NOX_INT_VALUE &&
      value2->type != NOX_FLOAT_VALUE) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid value 2: type %s\n",
      NoxDebug_value_type_name(value2->type)
    );

    return NOX_BOOL_FALSE;
  }

  NoxObject_vm_value* value1 = NULL;

  if (instr->opcode != NOX_BC_NEG) {
    value1 = NoxVM_stack_peek(1);

    if (value1 == NULL) {
      NOX_VM_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "propagation: cannot get value 1\n"
      );

      return NOX_BOOL_FALSE;
    }

    if (value1->type != NOX_INT_VALUE &&
        value1->type != NOX_FLOAT_VALUE) {
      NOX_VM_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "invalid value 1: type %s\n",
        NoxDebug_value_type_name(value1->type)
      );

      return NOX_BOOL_FALSE;
    }
  }

  NoxObject_vm_value v;

  if (instr->opcode == NOX_BC_NEG)
    { v.type = value1->type; }
  else if (value1->type == NOX_FLOAT_VALUE ||
           value1->type == NOX_FLOAT_VALUE) 
    { v.type = NOX_FLOAT_VALUE; }
  else v.type = NOX_INT_VALUE;

  switch (instr->opcode) {
    case NOX_BC_NEG: {
      if (v.type == NOX_INT_VALUE)
        { v.data.integer = -value2->data.integer; }
      else { v.data.floating = -value2->data.floating; }
    } break;

    case NOX_BC_ADD: {
      if (v.type == NOX_INT_VALUE)
      { v.data.integer = 
          value1->data.integer + value2->data.integer; }
      else
      { v.data.floating = 
          ((value1->type == NOX_INT_VALUE)
            ? value1->data.integer
            : value1->data.floating)
          + 
          ((value2->type == NOX_INT_VALUE)
            ? value2->data.integer
            : value2->data.floating);
      }
    } break;

    case NOX_BC_SUB: {
      if (v.type == NOX_INT_VALUE)
      { v.data.integer = 
          value1->data.integer - value2->data.integer; }
      else
      { v.data.floating = 
          ((value1->type == NOX_INT_VALUE)
            ? value1->data.integer
            : value1->data.floating)
          -
          ((value2->type == NOX_INT_VALUE)
            ? value2->data.integer
            : value2->data.floating);
      }
    } break;

    case NOX_BC_MUL: {
      if (v.type == NOX_INT_VALUE)
      { v.data.integer = 
          value1->data.integer * value2->data.integer; }
      else
      { v.data.floating = 
          ((value1->type == NOX_INT_VALUE)
            ? value1->data.integer
            : value1->data.floating)
          *
          ((value2->type == NOX_INT_VALUE)
            ? value2->data.integer
            : value2->data.floating);
      }
    } break;

    case NOX_BC_DIV: {
      if (v.type == NOX_INT_VALUE)
      { v.data.integer = 
          value1->data.integer / value2->data.integer; }
      else
      { v.data.floating = 
          ((value1->type == NOX_INT_VALUE)
            ? value1->data.integer
            : value1->data.floating)
          /
          ((value2->type == NOX_INT_VALUE)
            ? value2->data.integer
            : value2->data.floating);
      }
    } break;

    case NOX_BC_MOD: {
      if (v.type == NOX_INT_VALUE)
      { v.data.integer = 
          value1->data.integer % value2->data.integer; }
      else
      { v.data.floating = fmod(
          ((value1->type == NOX_INT_VALUE)
            ? value1->data.integer
            : value1->data.floating),
          ((value2->type == NOX_INT_VALUE)
            ? value2->data.integer
            : value2->data.floating)
        );
      } break;
    }

    default: {
      NOX_VM_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "opcode %s not compatible at called function\n",
        NoxDebug_bc_opcode_name(instr->opcode)
      );

      return NOX_BOOL_FALSE;
    }
  }

  size_t n = (instr->opcode == NOX_BC_NEG) ? 1 : 2;

  if (!NoxVM_pop(n)) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: failed to pop %zu %s from stack\n",
      n, n == 2 ? "values" : "value"
    );

    return NOX_BOOL_FALSE;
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


static inline Nox_BooleanType
NoxVM_instr_expr_comparison
  (NoxObject_bc_instr* instr) {
  NOX_VM_EVALUATE(NOX_BOOL_FALSE);

  if (instr == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "instruction = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxObject_vm_value* value2 =
    NoxVM_stack_peek(0);

  if (value2 == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: cannot get value 2\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxObject_vm_value* value1 = NoxVM_stack_peek(1);

  if (value1 == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: cannot get value 1\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxVM_cmp_fn comparators[] = {
    NoxVM_cmp_eq, NoxVM_cmp_neq,
    NoxVM_cmp_gt, NoxVM_cmp_gte,
    NoxVM_cmp_lt, NoxVM_cmp_lte
  };

  NoxVM_cmp_fn comparator = comparators[instr->opcode - NOX_BC_EQ];

  NoxObject_vm_value v;
  v.type = NOX_BOOL_VALUE;
  v.data.boolean = comparator(NoxVM_cmp_values(value1, value2));

  if (!NoxVM_pop(2)) /* 2 values used */ {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: failed to pop 2 values from stack\n"
    );

    return NOX_BOOL_FALSE;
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


static inline Nox_BooleanType
NoxVM_instr_expr_logical
  (NoxObject_bc_instr* instr) {
  NOX_VM_EVALUATE(NOX_BOOL_FALSE);

  if (instr == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "instruction = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxObject_vm_value* value2 =
    NoxVM_stack_peek(0);

  if (value2 == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: cannot get value 2\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (value2->type != NOX_BOOL_VALUE) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "value 2 type != bool\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxObject_vm_value* value1 = NULL;

  if (instr->opcode != NOX_BC_NOT) {
    value1 = NoxVM_stack_peek(1);

    if (value1 == NULL) {
      NOX_VM_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "propagation: cannot get value 1\n"
      );

      return NOX_BOOL_FALSE;
    }

    if (value1->type != NOX_BOOL_VALUE) {
      NOX_VM_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "value 1 type != bool\n"
      );

      return NOX_BOOL_FALSE;
    }
  }

  NoxObject_vm_value v;
  v.type = NOX_BOOL_VALUE;

  switch (instr->opcode) {
    case NOX_BC_NOT: {
      v.data.boolean = (Nox_BooleanType)
        (!value2->data.boolean);
    } break;

    default: {
      NOX_VM_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "opcode %s not compatible at called function\n",
        NoxDebug_bc_opcode_name(instr->opcode)
      );

      return NOX_BOOL_FALSE;
    }
  }

  size_t n = instr->opcode == NOX_BC_NOT ? 1 : 2;

  if (!NoxVM_pop(n)) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: failed to pop %zu %s from stack\n",
      n, n == 2 ? "values" : "value"
    );

    return NOX_BOOL_FALSE;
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
/*==================================================*/


static inline Nox_BooleanType
NoxVM_instr_expression(void) {
  NOX_VM_EVALUATE(NOX_BOOL_FALSE);

  NoxObject_bc_instr* instr = NoxVM_peek();

  if (instr == NULL) {
    NOX_VM_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "instr = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  NOX_VM_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "opcode = %s\n",
    NoxDebug_bc_opcode_name(instr->opcode)
  );

  if (
    NoxVM_match(NOX_BC_ADD) ||
    NoxVM_match(NOX_BC_SUB) ||
    NoxVM_match(NOX_BC_MUL) ||
    NoxVM_match(NOX_BC_DIV) ||
    NoxVM_match(NOX_BC_MOD) ||
    NoxVM_match(NOX_BC_NEG)
  ) { return NoxVM_instr_expr_arithmetic(instr); }

  if (
    NoxVM_match(NOX_BC_EQ)  ||
    NoxVM_match(NOX_BC_NEQ) ||
    NoxVM_match(NOX_BC_GT)  ||
    NoxVM_match(NOX_BC_GTE) ||
    NoxVM_match(NOX_BC_LT)  ||
    NoxVM_match(NOX_BC_LTE)
  ) { return NoxVM_instr_expr_comparison(instr); }

  if (NoxVM_match(NOX_BC_NOT)) 
    { return NoxVM_instr_expr_logical(instr); }

  NOX_VM_DEBUG_LOG(
    NOX_DEBUG_FATAL,
    "opcode %s not handled at called function\n",
    NoxDebug_bc_opcode_name(instr->opcode)
  );
  
  return NOX_BOOL_FALSE;
}