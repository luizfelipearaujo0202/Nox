#pragma once


#include "../error/error_structures.h"

#include "../var/var.h"

#include "../structures/ast_structures.h"
#include "../structures/exec_structures.h"
#include "../structures/structures.h"

#include "../aux_files/debug.h"
#include "../aux_files/globals.h"
#include "../aux_files/dynamic_array.h"
#include "../var/var_scope.h"

#include <stdlib.h>
#include <string.h>

#include "executor_aux.h"


// CALCULATE HELPER
// Gets a comparable string copy from a literal or identifier.
// The returned copy belongs to the caller.
static inline char*
  NoxExec_get_string(
    NoxObject_exec_context* c,
    NoxObject_AST_node* node,
    Nox_BooleanType* is_string_flag,
    Nox_BooleanType* is_null_flag
  ) { 
  *is_string_flag = NOX_BOOL_FALSE;
  *is_null_flag = NOX_BOOL_FALSE;
  if (node == NULL || !NoxExec_context_is_valid(c)) 
    { return NULL; }

  if (node->type == NOX_AST_LITERAL) {
    NoxObject_token* t = node->data.token;
    if (t == NULL) { return NULL; }

    if (t->literal_type == NOX_VALUE_STRING_LITERAL) {
      char* out = (char*)NoxAux_unescape_continuation(t);
      if (out != NULL)
        { *is_string_flag = NOX_BOOL_TRUE; }
      return out;
    }

    if (t->literal_type == NOX_VALUE_NULL_LITERAL)
      { *is_null_flag = NOX_BOOL_TRUE; }

    return NULL;
  }

  else if (node->type == NOX_AST_IDENTIFIER) {
    char key[node->data.token->length + 1];
    memcpy(
      key,
      node->data.token->start,
      node->data.token->length
    );
    key[node->data.token->length] = '\0';

    NoxObject_scope_stack_result find_res = 
      NoxScopeStack_get_owner(c, key);

    if (!find_res.found || find_res.var->value == NULL) 
      { return NULL; }

    if (find_res.var->value->type == NOX_NULL_VALUE) {
      *is_null_flag = NOX_BOOL_TRUE;
      return NULL;
    }

    if (find_res.var->value->type == NOX_STRING_VALUE) {
      const char* src = find_res.var->value->data.v_string;
      if (src == NULL) {
        *is_null_flag = NOX_BOOL_TRUE;
        return NULL;
      }

      size_t len = strlen(src);
      char* out = (char*)NOX_MEM_ALLOC(len + 1);
      if (out == NULL) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "EXECUTOR",
          "get_string",
          "failed to copy string value\n"
        );
        return NULL;
      }
      memcpy(out, src, len + 1);
      *is_string_flag = NOX_BOOL_TRUE;
      return out;
    }

    return NULL;
  }

  return NULL;
}

static inline NoxObject_calc_result
NoxExec_calculate(NoxObject_exec_context* c)
{
  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "EXECUTOR",
    "calculate",
    "Inicializado\n"
  );

  NoxObject_calc_result r;
  r.status = NOX_CALC_OK;
  r.result = 0.0f;
  r.is_float = NOX_BOOL_FALSE;

  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "EXECUTOR",
    "calculate",
    "NoxObject_calc_result 'r' criado\n"
  );

  if (!NoxExec_context_is_valid(c)) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "EXECUTOR",
      "calculate",
      "context invalid\n"
    );
    r.status = NOX_CALC_INVALID_ACCESS;
    return r;
  }

  NoxObject_AST_node* node = c->node;
  if (node == NULL) {
    node = *(NoxObject_AST_node**)\
      NoxDynaArr_get(c->program->statements, c->index);

    if (node == NULL) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "EXECUTOR",
        "calculate",

        "argumentos [NULL]\n"
      );
      r.status = NOX_CALC_INVALID_ACCESS;
      return r;
    }
    c->node = node;
  }

  if (node->type != NOX_AST_BINARY) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_VERIFY,
      "EXECUTOR",
      "calculate",
      "argumentos [NOT BINARY]\n"
    );
    r.status = NOX_CALC_INVALID_AST_TYPE;
    return r;
  }
  NOX_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "EXECUTOR",
    "calculate",
    "argumentos [OK]\n"
  );

  NOX_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "EXECUTOR",
    "calculate",
    "Left: %s | Right: %s\n",
    (node->data.binary.left == NULL ? "[NULL]" : "[OK]"),
    (node->data.binary.right == NULL ? "[NULL]" : "[OK]")
  );

  if (
    (
      node->data.binary.left == NULL ||
      node->data.binary.left->data.token == NULL
    ) || (
      node->data.binary.right == NULL ||
      node->data.binary.right->data.token == NULL
    )
  ) { r.status = NOX_CALC_INVALID_ACCESS; return r; }

  NOX_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "EXECUTOR",
    "calculate",
    "Left type: %s | Right type: %s",
    NoxDebug_show_ast_type(node->data.binary.left),
    NoxDebug_show_ast_type(node->data.binary.right)
  );

  double left = 0;
  double right = 0;

  const Nox_ASTOperator op = 
    node->data.binary.op;

  NOX_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "EXECUTOR",
    "calculate",
    "op=%s | left=%s | right=%s\n",
    NoxDebug_operator_name(op),
    NoxDebug_show_ast_type(node->data.binary.left),
    NoxDebug_show_ast_type(node->data.binary.right)
  );

  // Desvio lógico:
  // Calcula operações lógicas ANTES de
  // expressões aritméticas para evitar
  // conversões indevidas.
  if (op == NOX_AST_AND || op == NOX_AST_OR) {
    Nox_BooleanType left_bool =
      NOX_BOOL_FALSE;//----------
    Nox_BooleanType right_bool =
      NOX_BOOL_FALSE;//----------

    Nox_BooleanType left_ok =
      NoxExec_eval_condition(
        c, node->data.binary.left,
        &left_bool
      );

    Nox_BooleanType right_ok =
      NoxExec_eval_condition(
        c, node->data.binary.right,
        &right_bool
      );

    NOX_DEBUG_LOG(
      NOX_DEBUG_VERIFY,
      "EXECUTOR",
      "calculate",
      "logico op=%s | left=%d | right=%d | ok=%d/%d\n",
      NoxDebug_operator_name(op),
      (int)left_bool, (int)right_bool,
      (int)left_ok, (int)right_ok
    );

    // Uma condição inválida: erro
    if (!left_ok || !right_ok) {
      // Error already registered
      r.status = NOX_CALC_INVALID_EXPRESSION;
      return r;
    }

    if (op == NOX_AST_AND)
    { r.result = (left_bool && right_bool) ? 1.0f : 0.0f; }
    else 
    { r.result = (left_bool || right_bool) ? 1.0f : 0.0f; }

    r.is_float = NOX_BOOL_FALSE;
    return r;
  }

  // Desvio para comparação de strings
  if (
    op == NOX_AST_EQUAL || op == NOX_AST_NOT_EQUAL ||
    op == NOX_AST_LESS || op == NOX_AST_GREATER ||
    op == NOX_AST_LESS_EQUAL || op == NOX_AST_GREATER_EQUAL
  ) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_INFO,
      "EXECUTOR",
      "calculate",
      "comparação de strings detectada\n"
    );

    Nox_BooleanType left_is_str =
      NOX_BOOL_FALSE;
    Nox_BooleanType left_is_null =
      NOX_BOOL_FALSE;
    char* left_str = 
      NoxExec_get_string(
        c, node->data.binary.left,
        &left_is_str, &left_is_null
      );

    Nox_BooleanType right_is_str =
      NOX_BOOL_FALSE;
    Nox_BooleanType right_is_null =
      NOX_BOOL_FALSE;
    char* right_str =
      NoxExec_get_string(
        c, node->data.binary.right,
        &right_is_str, &right_is_null
      );

    int cmp = 0;

    // At least 1 is string or null
    if (
      left_is_str || right_is_str ||
      left_is_null || right_is_null
    ) {
      // Text only answers "same or different", never "bigger or smaller".
      if ((left_is_str && right_is_str) &&
          op != NOX_AST_EQUAL && op != NOX_AST_NOT_EQUAL) {
        const NoxObject_token* t =
          left_is_str 
          ? NoxAST_get_first_token(node->data.binary.left)
          : NoxAST_get_first_token(node->data.binary.right);

        if (!NoxExec_create_error(
            c,
            NOX_ERROR,
            NOX_ERROR_TYPE,
            NULL,
            (t != NULL) ? (int)t->line : 0,
            (t != NULL) ? (int)t->column : 0,
            (t != NULL) ? (int)(t->column + t->length) : 0,
            "strings only support \"==\" or \"!=\""
          )) {
          NOX_DEBUG_LOG(
            NOX_DEBUG_FATAL,
            "EXECUTOR",
            "calculate",
            "falha ao criar erro 'strings only support \"==\" or \"!=\"'\n"
          );
        }
        r.status = NOX_CALC_INVALID_EXPRESSION;
        NOX_MEM_FREE(left_str);
        NOX_MEM_FREE(right_str);
        return r;
      }

      if (left_is_null && right_is_null)
        { cmp = op == NOX_AST_EQUAL ? 1 : 0; }

      else if (left_is_null || right_is_null)
        { cmp = 1; } // null is never the same as text or number

      else if (left_is_str && right_is_str) {
        cmp = strcmp(left_str, right_str);
      }

      else
        { cmp = 1; } // text is never the same as a number

      NOX_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "EXECUTOR",
        "calculate",
        "cmp = %d\n",
        cmp
      );

      if (op == NOX_AST_EQUAL)
        { r.result = (cmp == 0); }
      else
        { r.result = (cmp != 0); }

      r.is_float = NOX_BOOL_FALSE;
      NOX_MEM_FREE(left_str);
      NOX_MEM_FREE(right_str);
      return r;
    }

    NOX_MEM_FREE(left_str);
    NOX_MEM_FREE(right_str);
  }

  Nox_BooleanType st_left_is_float =
    NOX_BOOL_FALSE;
  Nox_CalcStatus st_left =
    NoxExec_eval_operand(
      c, node->data.binary.left, 
      &left, &st_left_is_float
    );
  if (st_left != NOX_CALC_OK) {
      r.status = st_left;
      return r;
  }

  Nox_BooleanType st_right_is_float =
    NOX_BOOL_FALSE;
  Nox_CalcStatus st_right =
    NoxExec_eval_operand(
      c, node->data.binary.right, 
      &right, &st_right_is_float
    );
  if (st_right != NOX_CALC_OK) {
      r.status = st_right;
      return r;
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "EXECUTOR",
    "calculate",
    "operandos left=%.6f (%s, float=%d) | right=%.6f (%s, float=%d)\n",
    left, NoxDebug_show_calc_status(st_left), (int)st_left_is_float,
    right, NoxDebug_show_calc_status(st_right), (int)st_right_is_float
  );

  double res = 0;

  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY, "EXECUTOR", "calculate", "operator: %s\n", 
    NoxDebug_show_ast_operator(node->data.binary.op));
  
  if (op == NOX_AST_PLUS) 
    { res = left + right; } 
  else if (op == NOX_AST_MINUS)
    { res = left - right; }
  else if (op == NOX_AST_MULTIPLY)
    { res = left * right; }
  else if (op == NOX_AST_DIVIDE)
  { 
    const NoxObject_token* t =
      node->data.binary.right->data.token;

    if (right == 0) {
      NoxExec_create_error(
        c,
        NOX_ERROR,
        NOX_ERROR_EXPRESSION,
        NULL,
        t->line,
        t->column,
        t->column +
          t->length,
        "division by zero"
      );
      r.status = NOX_CALC_DIVISION_BY_ZERO; 
      return r; 
    }
    else if (left == 0)
      { res = 0; }
    else 
      { res = left / right; } 
  }
  else if (op == NOX_AST_MODULE)
  {
    const NoxObject_token* t =
      node->data.binary.right->data.token;

    if (right == 0) {
      NoxExec_create_error(
        c,
        NOX_ERROR,
        NOX_ERROR_EXPRESSION,
        NULL,
        t->line,
        t->column,
        t->column +
          t->length,
        "division by zero"
      );
      r.status = NOX_CALC_DIVISION_BY_ZERO; 
      return r; 
    }
    else if (left == 0)
      { res = 0; }
    else 
      /* Module is integer-only: truncating keeps the result type honest. */
      { res = (double)((long long)left % (long long)right); }
  }

  else if (op == NOX_AST_EQUAL)
    { res = (left == right); }
  else if (op == NOX_AST_NOT_EQUAL)
    { res = (left != right); }
  else if (op == NOX_AST_LESS)
    { res = (left < right); }
  else if (op == NOX_AST_GREATER)
    { res = (left > right); }
  else if (op == NOX_AST_LESS_EQUAL)
    { res = (left <= right); }
  else if (op == NOX_AST_GREATER_EQUAL)
    { res = (left >= right); }

  else if (op == NOX_AST_AND)
    { res = (left && right) ? 1 : 0; }
  else if (op == NOX_AST_OR)
    { res = (left || right) ? 1 : 0; }

  r.result = res;
  r.is_float = (op == NOX_AST_MODULE)
  ? NOX_BOOL_FALSE
  : ((st_left_is_float || st_right_is_float)
    ? NOX_BOOL_TRUE
    : NOX_BOOL_FALSE);
  NOX_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "EXECUTOR",
    "calculate",
    "resultado op=%s -> %.6f | status=%s | is_float=%d\n",
    NoxDebug_operator_name(op), r.result,
    NoxDebug_show_calc_status(r.status), (int)r.is_float
  );
  return r;
}