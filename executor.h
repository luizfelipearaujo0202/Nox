#pragma once

#include "debug.h"

#include "error.h"
#include "error/error_aux.h"
#include "error/error_registry.h"
#include "error/error_structures.h"

#include "globals.h"
#include "var/var.h"
#include "var/var_table.h"

#include "structures/ast_structures.h"
#include "structures/exec_structures.h"
#include "structures/structures.h"

#include "dynamic_array.h"
#include "var/var_scope.h"

#include "mem_logger.h"

#include <math.h>
#include <errno.h>
#include <string.h>
#include <stdarg.h>

/*
=======================
====     UTILS     ====
=======================
*/

static inline Nox_BooleanType
  NoxExec_context_is_valid(
    NoxObject_exec_context* c
  ) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_VERIFY,
      "EXECUTOR",
      "context_is_valid",
      "c=%p | program=%p | scope=%p | table=%p\n",
      (void*)c,
      (c != NULL) ? (void*)c->program : NULL,
      (c != NULL) ? (void*)c->scope : NULL,
      (c != NULL) ? (void*)c->table : NULL
    );
    if (
      c != NULL &&
      c->program != NULL &&
      NoxDynaArr_is_valid(c->program->statements) &&
      NoxScopeStack_is_valid(c->scope) &&
      c->table != NULL
    ) { return NOX_BOOL_TRUE;} 
    else return NOX_BOOL_FALSE;
  }

static inline Nox_BooleanType
NoxExec_create_error(
    NoxObject_exec_context* c,
    Nox_ErrorSeverity severity,
    Nox_ErrorType type,
    NoxObject_error_note* note,
    int line,
    int c_start,
    int c_end,
    const char* format,
    ...
) {
  if (!NoxExec_context_is_valid(c))
    { return NOX_BOOL_FALSE; }
  if (
    c->errors == NULL ||
    c->errors->registry == NULL ||
    format == NULL
  )
    { return NOX_BOOL_FALSE; }

  NOX_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "EXECUTOR",
    "create_error",
    "line=%d | col=%d-%d | type=%d | fmt='%s'\n",
    line, c_start, c_end, (int)type, format
  );

  if (note != NULL && !NoxError_note_is_valid(note))
    { return NOX_BOOL_FALSE; }

  char msg[512];
  va_list args;
  va_start(args, format);
  vsnprintf(msg, sizeof(msg), format, args);
  va_end(args);

  NoxObject_error* e = NoxError_create(
    c->errors->filename,
    type,
    severity,
    msg,
    line,
    c_start,
    c_end,
    note
  );
  if (e == NULL)
    { return NOX_BOOL_FALSE; }

  NoxError_register(
    c->errors->registry,
    e
  );

  NoxError_free(e);

  return NOX_BOOL_TRUE;
}

// =======================

// forward declaration to eval_operand function
static inline NoxObject_calc_result
  NoxExec_calculate(NoxObject_exec_context* c);

static inline Nox_CalcStatus
  NoxExec_eval_operand(
    NoxObject_exec_context* c,
    NoxObject_AST_node* operand,
    double* out_val,
    Nox_BooleanType* is_float
  ) {
  if (operand == NULL) return NOX_CALC_INVALID_ACCESS;

  NOX_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "EXECUTOR",
    "eval_operand",
    "node=%s | token=%s | literal=%s\n",
    NoxDebug_show_ast_type(operand),
    NoxDebug_show_token(NoxAST_get_first_token(operand)),
    (operand->type == NOX_AST_LITERAL)
      ? NoxDebug_show_token_type(operand->data.token)
      : "-"
  );

  if (operand->type == NOX_AST_BINARY) {
    NoxObject_exec_context sub_ctx = *c;
    sub_ctx.node = operand;
    NoxObject_calc_result res = NoxExec_calculate(&sub_ctx);
    NOX_DEBUG_LOG(
      NOX_DEBUG_VERIFY,
      "EXECUTOR",
      "eval_operand",
      "binary -> status=%s | result=%.6f | is_float=%s\n",
      NoxDebug_show_calc_status(res.status),
      res.result, (res.is_float) ? "true" : "false"
    );
    if (res.status != NOX_CALC_OK) return res.status;
    *out_val = res.result;
    *is_float = res.is_float;
    return NOX_CALC_OK;
  }

  if (operand->type == NOX_AST_LITERAL) {
    if (
        operand->data.token->literal_type == NOX_VALUE_TRUE ||
        operand->data.token->literal_type == NOX_VALUE_FALSE
      ) {
      // Booleans compare as 0/1; no float flag so the result stays integral.
      *out_val = (operand->data.token->literal_type == NOX_VALUE_TRUE)
        ? 1.0 : 0.0;
      *is_float = NOX_BOOL_FALSE;
      return NOX_CALC_OK;
    }

    else if (
        operand->data.token->literal_type != NOX_VALUE_INT_LITERAL &&
        operand->data.token->literal_type != NOX_VALUE_FLOAT_LITERAL
      ) {
      NoxObject_token* t = operand->data.token;
      NoxExec_create_error(
        c,
        NOX_ERROR,
        NOX_ERROR_TYPE, 
        NULL,
        t->line, t->column, 
        t->column + t->length,
        "%.*s cannot be used as an integer",
        (int)t->length, t->start
      );
      return NOX_CALC_A_NOT_NUMBER;
    }
    *out_val = strtod(operand->data.token->start, NULL);
    *is_float = NOX_BOOL_FALSE;

    if (operand->data.token->literal_type == NOX_VALUE_FLOAT_LITERAL) 
      { *is_float = NOX_BOOL_TRUE; }

    NOX_DEBUG_LOG(
      NOX_DEBUG_VERIFY,
      "EXECUTOR",
      "eval_operand",
      "literal=%s -> value=%.6f | is_float=%s\n",
      NoxDebug_literal_type_name(
        operand->data.token->literal_type
      ),
      *out_val, (is_float) ? "true" : "false"
    );
    return NOX_CALC_OK;
  }

  if (operand->type == NOX_AST_IDENTIFIER) {
    NoxObject_token* t = operand->data.token;
    char key[t->length + 1];
    memcpy(key, t->start, t->length);
    key[t->length] = '\0';

    // Verification of native types
    if (strcmp(key, "bool") == 0 ||
        strcmp(key, "int") == 0 ||
        strcmp(key, "float") == 0 ||
        strcmp(key, "str") == 0) 
    {
      NoxExec_create_error(
          c,
          NOX_ERROR,
          NOX_ERROR_RUNTIME,
          NULL,
          t->line, t->column, t->column + t->length,
          "cannot use typename '%s' in conditional expression", 
          key
        );
        return NOX_CALC_A_NOT_NUMBER;
    }

    NoxObject_scope_stack_result find_res = 
      NoxScopeStack_get_owner(c, key);

    if (!find_res.found) {
        NoxExec_create_error(
          c,
          NOX_ERROR,
          NOX_ERROR_RUNTIME,
          NULL,
          t->line, t->column, t->column + t->length,
          "identifier '%s' not declared", 
          key
        );
        return NOX_CALC_INVALID_ACCESS;
    }
    if (find_res.var->value != NULL &&
        find_res.var->value->type == NOX_INVALID_VALUE) {
        // valor veneno: o erro original já foi registrado
        return NOX_CALC_INVALID_ACCESS;
    }
    if (
        find_res.var->value == NULL || 
        (
          find_res.var->value->type != NOX_INT_VALUE &&
          find_res.var->value->type != NOX_FLOAT_VALUE &&
          find_res.var->value->type != NOX_BOOL_VALUE
        )
      ) {
        NoxObject_error_note* note =
          NoxError_create_note(
            "declared previously here:",
            find_res.var->declaration_token->line,
            find_res.var->declaration_token->column,
            find_res.var->declaration_token->column +
              find_res.var->declaration_token->length
          );

        NoxExec_create_error(
          c, 
          NOX_ERROR, 
          NOX_ERROR_TYPE,
          note,
          t->line, t->column, 
          t->column + t->length,
          "'%s' not a number", 
          key
        );
        return NOX_CALC_A_NOT_NUMBER;
    }

    NOX_DEBUG_LOG(
      NOX_DEBUG_VERIFY,
      "EXECUTOR",
      "eval_operand",
      "variavel='%s' | tipo=%s | token=%s\n",
      key,
      NoxDebug_value_type_name(find_res.var->value->type),
      NoxDebug_show_token(t)
    );

    NOX_DEBUG_LOG(
      NOX_DEBUG_VERIFY,
      "EXECUTOR",
      "eval_operand",
      "========= dump da variavel '%s' (needs 'draw' flag) =========\n",
      key
    );

    NoxDebug_show_var(find_res.var);

    NOX_DEBUG_LOG(
      NOX_DEBUG_VERIFY,
      "EXECUTOR",
      "eval_operand",
      "=============================================================\n"
    );

    if (find_res.var->value->type == NOX_INT_VALUE) {
      *out_val = (double)find_res.var->value->data.v_int;
      *is_float = NOX_BOOL_FALSE;
    }
    else if (find_res.var->value->type == NOX_BOOL_VALUE) {
      // Bool is 0/1 here, never a float: keeps == and != honest.
      *out_val = find_res.var->value->data.v_bool
        ? 1.0 : 0.0;
      *is_float = NOX_BOOL_FALSE;
    }
    else {
      *out_val = find_res.var->value->data.v_float;
      *is_float = NOX_BOOL_TRUE;
    }
    return NOX_CALC_OK;
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_ERROR,
    "EXECUTOR",
    "eval_operand",
    "nó não suportado: %s\n",
    NoxDebug_show_ast_type(operand)
  );
  return NOX_CALC_INVALID_AST_TYPE;
}


static inline Nox_BooleanType
NoxExec_eval_condition(
  NoxObject_exec_context* c,
  NoxObject_AST_node* node,
  Nox_BooleanType* bool_ptr
) {
  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "EXECUTOR",
    "eval_condition",
    "Iniciado!\n"
  );
  if (!NoxExec_context_is_valid(c))
    { NOX_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "EXECUTOR",
        "eval_condition",
        "contexto inválido\n"
      );
      return NOX_BOOL_FALSE; }

  NOX_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "EXECUTOR",
    "eval_condition",
    "node: %p | bool_ptr: %p\n",
    (void*)node, (void*)bool_ptr
  );

  if (node == NULL || bool_ptr == NULL) 
    { return NOX_BOOL_FALSE;}

  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "EXECUTOR",
    "eval_condition",
    "node type: %s\n",
    NoxDebug_ast_type_name(node->type)
  );

  NOX_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "EXECUTOR",
    "eval_condition",
    "token=%s | literal=%s | op=%s\n",
    NoxDebug_show_token(NoxAST_get_first_token(node)),
    (node->type == NOX_AST_LITERAL)
      ? NoxDebug_show_token_type(node->data.token) : "-",
    (node->type == NOX_AST_BINARY)
      ? NoxDebug_show_ast_operator(node->data.binary.op) : "-"
  );

  if (node->type == NOX_AST_BINARY) {
    NoxObject_exec_context sub_ctx = *c;
    sub_ctx.node = node;
    NoxObject_calc_result calc =
      NoxExec_calculate(&sub_ctx);

    NOX_DEBUG_LOG(
      NOX_DEBUG_VERIFY,
      "EXECUTOR",
      "eval_condition",
      "status do cálculo: %s\n",
      NoxDebug_show_calc_status(calc.status)
    );
    NOX_DEBUG_LOG(
      NOX_DEBUG_VERIFY,
      "EXECUTOR",
      "eval_condition",
      "calc.result=%.6f | is_float=%d\n",
      calc.result, (int)calc.is_float
    );
    if (calc.status != NOX_CALC_OK) 
      { return NOX_BOOL_FALSE; }

    *bool_ptr = (calc.result != 0.0f)
      ? NOX_BOOL_TRUE
      : NOX_BOOL_FALSE;
    return NOX_BOOL_TRUE;
  }

  if (node->type == NOX_AST_IDENTIFIER) {
    char key[node->data.token->length + 1];
    memcpy(
      key,
      node->data.token->start,
      node->data.token->length
    );
    key[node->data.token->length] = '\0';

    NoxObject_scope_stack_result find_res = 
      NoxScopeStack_get_owner(c, key);

    NOX_DEBUG_LOG(
      NOX_DEBUG_VERIFY,
      "EXECUTOR",
      "eval_condition",
      "variavel='%s' | tipo=%s | token=%s\n",
      key,
      (find_res.var != NULL && find_res.var->value != NULL)
        ? NoxDebug_value_type_name(find_res.var->value->type) 
        : "NULL",
      NoxDebug_show_token(node->data.token)
    );

    if (find_res.var == NULL) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "EXECUTOR",
        "eval_condition",
        "variável inexistente"
      );

      const NoxObject_token* t =
        node->data.token;

      if (!NoxExec_create_error(
        c, 
        NOX_ERROR,
        NOX_ERROR_NAME,
        NULL,
        t->line,
        t->column,
        t->column + t->length,
        "use of undefined identifier '%s'",
        key
      )) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "EXECUTOR",
          "eval_condition",
          "falha ao criar erro\n"
        );
      }

      return NOX_BOOL_FALSE;
    }

    if (find_res.var->value == NULL) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "EXECUTOR",
        "eval_condition",
        "valor de variável é NULL\n"
      );

      return NOX_BOOL_FALSE;
    }

    switch (find_res.var->value->type) {
      case NOX_BOOL_VALUE:
        *bool_ptr = find_res.var->value->data.v_bool;
        break;

      case NOX_INT_VALUE:
        *bool_ptr = (find_res.var->value->data.v_int != 0)
          ? NOX_BOOL_TRUE
          : NOX_BOOL_FALSE;
        break;

      case NOX_FLOAT_VALUE:
        *bool_ptr = (find_res.var->value->data.v_float != 0.0f)
          ? NOX_BOOL_TRUE
          : NOX_BOOL_FALSE;
        break;

      case NOX_STRING_VALUE:
        /* Token text no longer carries the quotes: any content is truthy. */
        *bool_ptr = (
          find_res.var->value->data.v_string != NULL &&
          strlen(find_res.var->value->data.v_string) > 0
        )
          ? NOX_BOOL_TRUE
          : NOX_BOOL_FALSE;
        break;

      case NOX_INVALID_VALUE:
        /*
        Valor veneno: o erro original já foi registrado.
        Avalia como falso em silêncio pra não gerar cascata.
        */
        *bool_ptr = NOX_BOOL_FALSE;
        return NOX_BOOL_TRUE;

      default: {
        NoxObject_error_note* note = 
          NoxError_create_note(
            "declared previously here:",
            find_res.var->declaration_token->line,
            find_res.var->declaration_token->column,
            find_res.var->declaration_token->column +
              find_res.var->declaration_token->length
          );
        if (note == NULL) {
          NOX_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "EXECUTOR",
            "eval_condition",
            "falha ao criar nota\n"
          );
        }

        const NoxObject_token* t =
          node->data.token;
        if (!NoxExec_create_error(
          c, NOX_ERROR,
          NOX_ERROR_NAME,
          note,
          t->line,
          t->column,
          t->column + t->length,
          "'%s' cannot be converted to 'bool'",
          NoxDebug_value_type_name_lower(find_res.var->value->type)
        )) {
          NOX_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "EXECUTOR",
            "eval_condition",
            "falha ao criar erro\n"
          );
        }

        return NOX_BOOL_FALSE;
      }
    }

    return NOX_BOOL_TRUE;
  }

  if (node->type == NOX_AST_LITERAL) {
    char* value_str = (char*)
      NOX_MEM_ALLOC(node->data.token->length + 1);

    if (value_str == NULL)
      { NOX_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "EXECUTOR",
          "eval_condition",
          "falha ao alocar 'value_str'\n"
        );
        return NOX_BOOL_FALSE; }
  
    memcpy(
      value_str,
      node->data.token->start,
      node->data.token->length
    );
    value_str[node->data.token->length] = '\0';

    switch (node->data.token->literal_type) {
      case NOX_VALUE_TRUE:
        *bool_ptr = NOX_BOOL_TRUE;
        break;

      case NOX_VALUE_FALSE:
        *bool_ptr = NOX_BOOL_FALSE;
        break;

      case NOX_VALUE_INT_LITERAL:
        *bool_ptr = (strtol(value_str, NULL, 10) != 0)
          ? NOX_BOOL_TRUE
          : NOX_BOOL_FALSE;
        break;

      case NOX_VALUE_FLOAT_LITERAL:
        *bool_ptr = (strtof(value_str, NULL) != 0)
          ? NOX_BOOL_TRUE
          : NOX_BOOL_FALSE;
        break;

      case NOX_VALUE_NULL_LITERAL:
        *bool_ptr = NOX_BOOL_FALSE;
        break;

      case NOX_VALUE_STRING_LITERAL:
        /* Quotes are gone from the token; only an empty string is false. */
        *bool_ptr = (strlen(value_str) > 0)
          ? NOX_BOOL_TRUE
          : NOX_BOOL_FALSE;
        break;

      default: {
        const NoxObject_token* t =
          node->data.token;
        if (!NoxExec_create_error(
          c, 
          NOX_ERROR,
          NOX_ERROR_NAME,
          NULL,
          t->line,
          t->column,
          t->column + t->length,
          "'%s' cannot be converted to 'bool'",
          value_str
        )) {
          NOX_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "EXECUTOR",
            "eval_condition",
            "falha ao criar erro\n"
          );
        }
        NOX_MEM_FREE(value_str);
        return NOX_BOOL_FALSE;
      }
    } 

    NOX_DEBUG_LOG(
      NOX_DEBUG_VERIFY,
      "EXECUTOR",
      "eval_condition",
      "literal=%s -> bool=%d | texto='%s'\n",
      NoxDebug_literal_type_name(
        node->data.token->literal_type
      ),
      (int)*bool_ptr, value_str
    );

    NOX_MEM_FREE(value_str);
    return NOX_BOOL_TRUE;
  }

  if (node->type == NOX_AST_UNARY) {
    Nox_BooleanType res = 
      NoxExec_eval_condition(
        c,
        node->data.unary.operation,
        bool_ptr
      );

    if (!res) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "EXECUTOR",
        "eval_condition",
        "recursion returned false\n"
      );
      return NOX_BOOL_FALSE;
    }

    /*====================== TODO ========================
    Adicionar novas operações envolvendo árvores do tipo
    UNARY
    ====================================================*/

    if (node->data.unary.operand == NOX_AST_NOT) {
      // Inverts the result
      if (*bool_ptr) {
        *bool_ptr = NOX_BOOL_FALSE;
      } else { *bool_ptr = NOX_BOOL_TRUE; }
    }

    NOX_DEBUG_LOG(
      NOX_DEBUG_VERIFY,
      "EXECUTOR",
      "eval_condition",
      "unary=%s -> bool=%d\n",
      NoxDebug_show_ast_operator(node->data.unary.operand),
      (int)*bool_ptr
    );
    return NOX_BOOL_TRUE;
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_ERROR,
    "EXECUTOR",
    "eval_condition",
    "tipo da AST desconhecido\n"
  );
  return NOX_BOOL_FALSE;
}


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
    "Left: %s | Right: %s",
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
      if (op != NOX_AST_EQUAL && op != NOX_AST_NOT_EQUAL) {
        const NoxObject_token* t =
          NoxAST_get_first_token(node);
        const char* msg =
          (left_is_null || right_is_null)
            ? "cannot compare null"
            : "strings only support '==' and '!='";
        NoxExec_create_error(
          c,
          NOX_ERROR,
          NOX_ERROR_TYPE,
          NULL,
          (t != NULL) ? (int)t->line : 0,
          (t != NULL) ? (int)t->column : 0,
          (t != NULL) ? (int)(t->column + t->length) : 0,
          msg
        );
        r.status = NOX_CALC_INVALID_EXPRESSION;
        NOX_MEM_FREE(left_str);
        NOX_MEM_FREE(right_str);
        return r;
      }

      if (left_is_null && right_is_null)
        { cmp = 0; }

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


static inline NoxLangObject_variable*
NoxExec_read_identifier(NoxObject_exec_context* c)
{
  if (!NoxExec_context_is_valid(c))
    { NOX_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "EXECUTOR",
        "read_identifier",
        "contexto inválido\n"
      );
      return NULL; }

  NoxObject_AST_node* node = c->node;
  if (node == NULL) {
       node = *(NoxObject_AST_node**)\
      NoxDynaArr_get(c->program->statements, c->index);
    if (node == NULL) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "EXECUTOR",
        "read_identifier",
        "node = null"
      );
      return NULL;
    }
    c->node = node;
  }

  if (node->type != NOX_AST_ASSIGNMENT)
    { NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "EXECUTOR",
        "read_identifier",
        "Tipo da AST diferente de ASSIGNMENT\n"
      );
      return NULL; }

  const NoxObject_token* t =
    node->data.assignment.identifier->data.token;

  if (t == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "EXECUTOR",
      "read_identifier",
      "Token do identifier é NULL\n"
    );
    return NULL;
  }

  size_t key_len = t->length;
  char* key = (char*)NOX_MEM_ALLOC(t->length + 1);
  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "EXECUTOR", 
    "read_identifier",
    "alocando 'key'"
  );

  if (key == NULL) { 
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "EXECUTOR", 
      "read_identifier",
      "erro ao alocar 'key'\n"
    );
    return NULL; 
  }
  NOX_DEBUG_LOG(NOX_DEBUG_TRACE, "", "", " [DONE]\n");

  memcpy(key, t->start, t->length);
  key[key_len] = '\0';

  NOX_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "EXECUTOR",
    "read_identifier",
    "coletando variável na stack: "
  );

  NoxObject_scope_stack_result find_res =
    NoxScopeStack_get_owner(c, key);

  if (!find_res.found) {
    NOX_DEBUG_LOG(NOX_DEBUG_ERROR, "", "", "[NULL]\n");

    NOX_DEBUG_LOG(
      NOX_DEBUG_VERIFY,
      "EXECUTOR",
      "read_identifier",
      "c->errors = %p | c->errors->registry = %p\n",
      (void*)c->errors,
      (void*)c->errors->registry
    );

    if (c->errors != NULL && c->errors->registry != NULL) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_INFO,
        "EXECUTOR",
        "read_identifier",
        "criando erro de runtime"
      );
      if (!NoxExec_create_error(
        c,
        NOX_ERROR,
        NOX_ERROR_RUNTIME,
        NULL,
        t->line,
        t->column,
        t->column +
          t->length,
        "variable '%.*s' not declared",
        (int)t->length, key
      )) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_VERIFY,
          "",
          "",
          ": ERROR\n"
        );
      }
      else {
        NOX_DEBUG_LOG(
          NOX_DEBUG_VERIFY,
          "",
          "",
          ": OK\n"
        );
      }
    }
    NOX_MEM_FREE(key);
    return NULL;
  }

  NoxLangObject_variable* var = find_res.var;
  NOX_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "EXECUTOR",
    "read_identifier",
    "[DONE] tipo=%s\n",
    NoxDebug_value_type_name(var->value->type)
  );

  NOX_MEM_FREE(key);
  return var;
}

static inline NoxLangObject_variable*
NoxExec_read_value(NoxObject_exec_context* c) 
{
  if (!NoxExec_context_is_valid(c))
    { NOX_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "EXECUTOR",
        "read_value",
        "contexto inválido\n"
      );
      return NULL; }

  NoxObject_AST_node* node = c->node;
  if (node == NULL) {
       node = *(NoxObject_AST_node**)\
      NoxDynaArr_get(c->program->statements, c->index);
    if (node == NULL) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "EXECUTOR",
        "read_value",
        "node = null"
      );

      return NULL;
    }
    c->node = node;
  }

  if (node->type != NOX_AST_ASSIGNMENT)
    { NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "EXECUTOR",
        "read_value",
        "Tipo da AST diferente de ASSIGNMENT\n"
      );
      return NULL; }

  const NoxObject_token* t =
    node->data.assignment.value->data.token;

  if (t == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "EXECUTOR",
      "read_value",
      "Token do value é NULL\n"
    );
    return NULL;
  }

  size_t key_len = t->length;
  char* key = (char*)NOX_MEM_ALLOC(t->length + 1);
  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "EXECUTOR",
    "read_value",
    "alocando 'key'"
  );

  if (key == NULL) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "EXECUTOR", 
        "read_value",
        "erro ao alocar 'key'\n"
      );
      return NULL; }
  NOX_DEBUG_LOG(NOX_DEBUG_TRACE, "", "", " [DONE]\n");

  memcpy(key, t->start, t->length);
  key[key_len] = '\0';

  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "EXECUTOR",
    "read_value",
    "coletando variável na stack: "
  );

  NoxObject_scope_stack_result find_res =
    NoxScopeStack_get_owner(c, key);

  if (!find_res.found) {
    NOX_DEBUG_LOG(NOX_DEBUG_ERROR, "", "", "[NULL]\n");

    NOX_DEBUG_LOG(
      NOX_DEBUG_VERIFY,
      "EXECUTOR",
      "read_value",
      "c->errors = %p | c->errors->registry = %p\n",
      (void*)c->errors,
      (void*)c->errors->registry
    );

    if (c->errors != NULL && c->errors->registry != NULL) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_INFO,
        "EXECUTOR",
        "read_value",
        "criando erro de runtime"
      );

      if (!NoxExec_create_error(
        c,
        NOX_ERROR,
        NOX_ERROR_RUNTIME,
        NULL,
        t->line,
        t->column,
        t->column +
          t->length,
        "variable '%.*s' not declared",
        (int)t->length, key
      )) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_VERIFY,
          "", "",
          ": ERROR\n"
        );
      }
      else {
        NOX_DEBUG_LOG(
          NOX_DEBUG_VERIFY,
          "", "",
          ": OK\n"
        );
      }
    }
    NOX_MEM_FREE(key);
    return NULL;
  }

  NoxLangObject_variable* var = find_res.var;

  NOX_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "EXECUTOR",
    "read_value",
    "[DONE] tipo=%s\n",
    NoxDebug_value_type_name(var->value->type)
  );

  NOX_MEM_FREE(key);
  return var;
}


static inline Nox_BooleanType
  NoxExec_resolve_if_value(
    NoxObject_exec_context* c,
    NoxObject_AST_node* if_node,
    NoxLangObject_value** out_value,
    char** out_value_str,
    Nox_BooleanType* is_shared
  ) {
  if (!NoxExec_context_is_valid(c))
    { return NOX_BOOL_FALSE; }

  if (if_node == NULL)
    { NOX_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "EXECUTOR",
        "resolve_if_value",
        "if_node = NULL\n"
      );
      return NOX_BOOL_FALSE; }

  if (if_node->type != NOX_AST_IF)
    { NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "EXECUTOR",
      "resolve_if_value",
      "if_node->type != NOX_AST_IF\n"
    ); 
    return NOX_BOOL_FALSE; }


  *out_value = NULL;
  *out_value_str = NULL;
  *is_shared = NOX_BOOL_FALSE;

  NoxObject_token* if_token =
    if_node->data.if_statement.if_token;

  // 0.1 if_token doesn't exists but node exists -> fallback
  if (if_token == NULL &&
      if_node->data.if_statement.condition != NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_TRACE,
      "EXECUTOR",
      "resolve_if_value",
      "if_token nulo -> fallback\n"
    );
    if_token = (NoxObject_token*)
      NoxAST_get_first_token(if_node);
  }

  // 0.2 if_token doesn't exists -> error
  if (if_token == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_TRACE,
      "EXECUTOR",
      "resolve_if_value",
      "if_token NULL\n"
    );
    return NOX_BOOL_FALSE;
  }

  // 1. Evaluation
  // 1.1 Empty condition
  if (if_node->data.if_statement.condition == NULL)
  {
    if (!NoxExec_create_error(
      c,
      NOX_ERROR,
      NOX_ERROR_SYNTAX,
      NULL,
      if_token->line,
      if_token->column,
      if_token->column + if_token->length,
      "empty condition cannot be evaluated"
    )) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "EXECUTOR",
        "resolve_if_value",
        "falha na criação do erro 'condição vazia'\n"
      );
    }

    return NOX_BOOL_FALSE;
  }

  // 1.2 Invalid condition
  Nox_BooleanType cond_eval =
    NOX_BOOL_FALSE;

  if (!NoxExec_eval_condition(
    c,
    if_node->data.if_statement.condition,
    &cond_eval
  )) {
    if (!NoxExec_create_error(
      c,
      NOX_ERROR,
      NOX_ERROR_SYNTAX,
      NULL,
      if_token->line,
      if_token->column,
      if_token->column + if_token->length,
      "condition cannot be evaluated"
    )) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "EXECUTOR",
        "resolve_if_value",
        "falha na criação do erro 'condição não pôde ser avaliada'\n"
      );
    }

    return NOX_BOOL_FALSE;
  }

  // 2. Choosing correct branch
  NoxObject_dynamic_array* block = (cond_eval)
    ? if_node->data.if_statement.then_branch
    : if_node->data.if_statement.else_branch;

  NoxObject_token* err_token = 
      (!cond_eval && 
        if_node->data.if_statement.else_token != NULL)
    ? if_node->data.if_statement.else_token
    : if_node->data.if_statement.if_token;


  // 2.1 Null Branch -> else branch doesn't exists
  if (block == NULL) {
    if (!NoxExec_create_error(
      c,
      NOX_ERROR,
      NOX_ERROR_SYNTAX,
      NULL,
      err_token->line,
      err_token->column,
      err_token->column + err_token->length,
      "conditional expression requires 'else'"
    )) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "EXECUTOR",
        "resolve_if_value",
        "falha na criação do erro 'expressão requer 'else''\n"
      );
    }

    return NOX_BOOL_FALSE;
  }

  // 2.2 Empty branch
  if (block->count == 0) {
    if (!NoxExec_create_error(
      c,
      NOX_ERROR,
      NOX_ERROR_SYNTAX,
      NULL,
      err_token->line,
      err_token->column,
      err_token->column + err_token->length,
      "empty conditional branch"
    )) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "EXECUTOR",
        "resolve_if_value",
        "falha ao criar erro de bloco vazio\n"
      );
    }

    return NOX_BOOL_FALSE;
  }

  // 3. Getting result value
  NoxObject_AST_node* expr = *(NoxObject_AST_node**)
    NoxDynaArr_get(block, block->count - 1);

  if (expr == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "EXECUTOR",
      "resolve_if_value",
      "expr = NULL\n"
    );
    return NOX_BOOL_FALSE;
  }

  // 4. Collecting value
  switch (expr->type) {

    case NOX_AST_IDENTIFIER: {
      // Nox_IDENTIFIER 4.1 allocating temporary string
      char* tmp = (char*)
        NOX_MEM_ALLOC(expr->data.token->length + 1);

      if (tmp == NULL) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "EXECUTOR",
          "resolve_if_value",
          "identifier tmp string = NULL\n"
        );
        return NOX_BOOL_FALSE;
      }

      // Nox_IDENTIFIER 4.2 copying token text to temporary string
      memcpy(
        tmp,
        expr->data.token->start,
        expr->data.token->length
      );
      tmp[expr->data.token->length] = '\0';

      *out_value_str = tmp;

      // Nox_IDENTIFIER 4.3 collecting identifier from 
      // stack
      NoxObject_scope_stack_result find_res =
        NoxScopeStack_get_owner(c, tmp);

      if (!find_res.found) {
        // variable NULL -> identifier not declared
        NoxObject_token* t = expr->data.token;

        if (!NoxExec_create_error(
          c,
          NOX_ERROR,
          NOX_ERROR_NAME,
          NULL,
          t->line,
          t->column,
          t->column + t->length,
          "use of undefined identifier '%.*s'",
          (int)t->length, t->start
        )) {
          NOX_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "EXECUTOR",
            "resolve_if_value",
            "falha na criação do erro 'uso de variável indefinida'\n"
          );
        }

        NOX_MEM_FREE(tmp);
        *out_value_str = NULL;
        return NOX_BOOL_FALSE;
      }

      *out_value = find_res.var->value;
      // No ref_count++: NoxLang_create deep-copies the value, so an
      // extra reference here would never be released by the caller.

      // Nox_IDENTIFIER 4.4 -> toggle 'is_shared' true
      // because it doesn't get freed at the final
      // of the function
      *is_shared = NOX_BOOL_TRUE;
    } break;

    case NOX_AST_BINARY: {
      // BINARY 4.1 create a sub_context
      NoxObject_exec_context sub_ctx = *c;
      sub_ctx.node = expr;

      // BINARY 4.2 calculates result of expression
      NoxObject_calc_result res =
        NoxExec_calculate(&sub_ctx);

      if (res.status != NOX_CALC_OK) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "EXECUTOR",
          "resolve_if_value",
          "'res' calculate não retornou 'ok'\n"
        );
        return NOX_BOOL_FALSE;
      }

      // BINARY 4.3 creates value based on operator
      Nox_ASTOperator op = 
        expr->data.binary.op;
      if (
        op == NOX_AST_EQUAL ||
        op == NOX_AST_NOT_EQUAL ||
        op == NOX_AST_GREATER ||
        op == NOX_AST_GREATER_EQUAL ||
        op == NOX_AST_LESS ||
        op == NOX_AST_LESS_EQUAL ||

        op == NOX_AST_AND ||
        op == NOX_AST_OR
      ) {
        // BINARY 4.3: logic operator -> bool value
        Nox_BooleanType bool_v = 
          (res.result != 0.0f)
          ? NOX_BOOL_TRUE
          : NOX_BOOL_FALSE;

        *out_value = NoxLang_value_create(
          NOX_BOOL_VALUE,
          (NoxLangObject_value_data){.v_bool = bool_v}
        );
      }
      else {
        // BINARY 4.3: not logic operator -> numeric value
        *out_value = (res.is_float)
          ? NoxLang_value_create(
              NOX_FLOAT_VALUE,
              (NoxLangObject_value_data){.v_float = res.result}
            )
          : NoxLang_value_create(
              NOX_INT_VALUE,
              (NoxLangObject_value_data){.v_int = (long)res.result}
            );
      }

      if (*out_value == NULL) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "EXECUTOR",
          "resolve_if_value",
          "falha ao alocar valor do resultado do if\n"
        );
        return NOX_BOOL_FALSE;
      }
    } break;

    case NOX_AST_LITERAL: {
      // Nox_LITERAL 4.1 collects token

      NoxObject_token* t = expr->data.token;

      // Nox_LITERAL 4.2 copying token text to temporary string
      char* cleaned = (char*)NoxAux_unescape_continuation(t);

      if (cleaned == NULL) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "EXECUTOR",
          "resolve_if_value",
          "failed to get 'cleaned' string\n"
        );
        return NOX_BOOL_FALSE;
      }

      *out_value_str = cleaned;

      // Nox_LITERAL 4.3 create value
      switch(t->literal_type) {
        case NOX_VALUE_NONE: {
          *out_value = NoxLang_value_create(
            NOX_NONE_VALUE, 
            (NoxLangObject_value_data){.v_none = NOX_BOOL_TRUE}
          );
        } break;

        case NOX_VALUE_NULL_LITERAL: {  
          *out_value = NoxLang_value_create(
            NOX_NULL_VALUE, 
            (NoxLangObject_value_data){.v_null = NOX_BOOL_TRUE}
          );  
        } break;  

        case NOX_VALUE_STRING_LITERAL: {
          *out_value = NoxLang_value_create(
            NOX_STRING_VALUE, 
            (NoxLangObject_value_data){.v_string = cleaned}
          );  
        } break;  

        case NOX_VALUE_INT_LITERAL: {  
          *out_value = NoxLang_value_create(
            NOX_INT_VALUE, 
            (NoxLangObject_value_data){.v_int = strtol(cleaned, NULL, 10)}
          );  
        } break;  

        case NOX_VALUE_FLOAT_LITERAL: {  
          *out_value = NoxLang_value_create(
            NOX_FLOAT_VALUE, 
            (NoxLangObject_value_data){.v_float = (double)strtof(cleaned, NULL)}
          );  
        } break;  

        case NOX_VALUE_TRUE: {  
          *out_value = NoxLang_value_create(
            NOX_BOOL_VALUE, 
            (NoxLangObject_value_data){.v_bool = NOX_BOOL_TRUE}
          );  
        } break;  

        case NOX_VALUE_FALSE: {  
          *out_value = NoxLang_value_create(
            NOX_BOOL_VALUE, 
            (NoxLangObject_value_data){.v_bool = NOX_BOOL_FALSE}
          );  
        } break;
      }

      if (*out_value == NULL) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "EXECUTOR",
          "resolve_if_value",
          "literal out_value = NULL\n"
        );
        // Ownership of 'cleaned' is handed out only on success.
        NOX_MEM_FREE(cleaned);
        *out_value_str = NULL;
        return NOX_BOOL_FALSE;
      }
    } break;

    case NOX_AST_IF: {
      // IF 4.1 calls the function recursively
      if (!NoxExec_resolve_if_value(
        c,
        expr,
        out_value,
        out_value_str,
        is_shared
      )) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "EXECUTOR",
          "resolve_if_value",
          "if recursivo retornou false\n"
        );
        return NOX_BOOL_FALSE;
      }
    } break;

    default: {
      const NoxObject_token* t =
        NoxAST_get_first_token(expr);
      int err_line = 0;
      int err_column = 0;
      int err_length = 0;

      /*
      'data' é union: data.token pode ser outro membro.
      Sem token, a âncora do erro fica em 0.
      */
      if (t != NULL) {
        err_line = t->line;
        err_column = t->column;
        err_length = t->length;
      }
      if (!NoxExec_create_error(
        c,
        NOX_ERROR,
        NOX_ERROR_NAME,
        NULL,
        err_line,
        err_column,
        err_column + err_length,
        "statement cannot be used as value expression"
      )) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "EXECUTOR",
          "resolve_if_value",
          "default falha na criação de erro\n"
        );
      }

      return NOX_BOOL_FALSE;
    }
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "EXECUTOR",
    "resolve_if_value",
    "out_value=%s\n",
    (*out_value != NULL)
      ? NoxDebug_value_type_name((*out_value)->type)
      : "NULL"
  );
  return (*out_value == NULL)
    ? NOX_BOOL_FALSE
    : NOX_BOOL_TRUE;
}



static inline Nox_BooleanType
NoxExec_write_identifier(NoxObject_exec_context* c)
{
  if (!NoxExec_context_is_valid(c))
    { return NOX_BOOL_FALSE; }

  NoxObject_AST_node* node = c->node;
  if (node == NULL) {
       node = *(NoxObject_AST_node**)\
      NoxDynaArr_get(c->program->statements, c->index);
    if (node == NULL) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "EXECUTOR",
        "read_value",
        "node = null"
      );

      return NOX_BOOL_FALSE;
    }
    c->node = node;
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "EXECUTOR",
    "write_identifier",
    "node: %p | type: %s\n",
    (void*)node,
    NoxDebug_show_ast_type(node)
  );
  NOX_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "EXECUTOR",
    "write_identifier",
    "assignment.identifier: %p | assignment.value: %p\n",
    (void*)node->data.assignment.identifier,
    (void*)node->data.assignment.value
  );

  if (node->type != NOX_AST_ASSIGNMENT)
    { return NOX_BOOL_FALSE; }

  if (
    node->data.assignment.identifier == NULL ||
    node->data.assignment.value == NULL
  ) { return NOX_BOOL_FALSE; }

  size_t key_len = 
    node->data.assignment.identifier->data.token->length;

  char* key = (char*)NOX_MEM_ALLOC(key_len + 1);
  if (key == NULL)
    { return NOX_BOOL_FALSE; }

  memcpy(
    key,
    node->data.assignment.identifier->data.token->start,
    key_len
  );
  key[key_len] = '\0';


  char* value_str = NULL;
  NoxLangObject_value* value = NULL;

  Nox_BooleanType is_shared =
    NOX_BOOL_FALSE; // Verifica se valor é de var existente

  // Verifica operações matemáticas vindo do value
  if (node->data.assignment.value->type == NOX_AST_BINARY)
  { 
    c->node = node->data.assignment.value;
    NoxObject_calc_result res =
      NoxExec_calculate(c); 
    c->node = node;

    if (res.status != NOX_CALC_OK) {
      NOX_MEM_FREE(key);
      return NOX_BOOL_FALSE;
    }

    Nox_ASTOperator op =
      node->data.assignment.value->data.binary.op;
    if (
      op == NOX_AST_EQUAL         ||
      op == NOX_AST_NOT_EQUAL     ||
      op == NOX_AST_GREATER       ||
      op == NOX_AST_GREATER_EQUAL ||
      op == NOX_AST_LESS          ||
      op == NOX_AST_LESS_EQUAL    ||
      op == NOX_AST_AND           ||
      op == NOX_AST_OR
    ) {
      value = NoxLang_value_create(
        NOX_BOOL_VALUE,
        (NoxLangObject_value_data){
          .v_bool = (res.result != 0)
            ? NOX_BOOL_TRUE
            : NOX_BOOL_FALSE
        }
      );
    }
    else {
      value = (res.is_float)
      ? NoxLang_value_create(
          NOX_FLOAT_VALUE,
          (NoxLangObject_value_data){.v_float = res.result}
        )
      : NoxLang_value_create(
          NOX_INT_VALUE,
          (NoxLangObject_value_data){.v_int = (long)res.result}
        );
    }
  }
  else if (node->data.assignment.value->type == NOX_AST_IF) {
    if (!NoxExec_resolve_if_value(
      c,
      node->data.assignment.value,
      &value,
      &value_str,
      &is_shared
    )) {
      NOX_MEM_FREE(key);
      return NOX_BOOL_FALSE;
    }
  }
  else if (node->data.assignment.value->type == NOX_AST_UNARY) {
    Nox_BooleanType res =
      NOX_BOOL_FALSE;

    if (!NoxExec_eval_condition(
      c,
      node->data.assignment.value,
      &res
    )) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "EXECUTOR",
        "write_identifier",
        "condição não pôde ser avaliada\n"
      );

      NoxObject_token* t =
        node->data.assignment.value->data.token;
      if (!NoxExec_create_error(
        c,
        NOX_ERROR,
        NOX_ERROR_SYNTAX,
        NULL,
        t->line,
        t->column,
        t->column + t->length,
        "condition cannot be evaluated"
      )) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "EXECUTOR",
          "write_identifier",
          "falha na criação do erro 'condição não pôde ser avaliada'\n"
        );
      }

      NOX_MEM_FREE(key);
      NOX_MEM_FREE(value_str);
      return NOX_BOOL_FALSE;
    }

    value = NoxLang_value_create(
      NOX_BOOL_VALUE,
      (NoxLangObject_value_data){.v_bool = res}
    );
  }
  else if (node->data.assignment.value->data.token == NULL)
    { NOX_MEM_FREE(key);
      return NOX_BOOL_FALSE; }

  /*
  Verifica se uma variável utilizada no valor existe
  */
  NoxLangObject_variable* existing_var = NULL;
  if (
    node->data.assignment.value->type == NOX_AST_IDENTIFIER || 
    (
      node->data.assignment.value->type == NOX_AST_LITERAL && 
      node->data.assignment.value->data.token->type == NOX_IDENTIFIER
    )
  ) { 
    existing_var = NoxExec_read_value(c);
    if (existing_var != NULL) {
      value = existing_var->value;
      is_shared = NOX_BOOL_TRUE; // veio de outra variavel
    }
    else {
      // read_value já trata o erro
      NOX_MEM_FREE(key);
      NOX_MEM_FREE(value_str);
      return NOX_BOOL_FALSE;
    }
  }
  else if (node->data.assignment.value->type == NOX_AST_LITERAL) {
    const NoxObject_token* t =
      node->data.assignment.value->data.token;
    value_str = (char*)
      NoxAux_unescape_continuation((NoxObject_token*)t);

    if (value_str == NULL) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "EXECUTOR",
        "write_identifier",
        "value_str = NULL\n"
      );
      NOX_MEM_FREE(key);
      return NOX_BOOL_FALSE;
    }

    switch (node->data.assignment.value->data.token->literal_type)
    {
      case NOX_VALUE_NONE: {
        value = NoxLang_value_create(
          NOX_NONE_VALUE, 
          (NoxLangObject_value_data){.v_none = NOX_BOOL_TRUE}
        );
      } break;

      case NOX_VALUE_NULL_LITERAL: {  
        value = NoxLang_value_create(
          NOX_NULL_VALUE, 
          (NoxLangObject_value_data){.v_null = NOX_BOOL_TRUE}
        );  
      } break;  

      case NOX_VALUE_STRING_LITERAL: {  
        value = NoxLang_value_create(
          NOX_STRING_VALUE, 
          (NoxLangObject_value_data){.v_string = value_str}
        );  
      } break;  

      case NOX_VALUE_INT_LITERAL: {  
        value = NoxLang_value_create(
          NOX_INT_VALUE, 
          (NoxLangObject_value_data){.v_int = strtol(value_str, NULL, 10)}
        );  
      } break;  

      case NOX_VALUE_FLOAT_LITERAL: {  
        value = NoxLang_value_create(
          NOX_FLOAT_VALUE, 
          (NoxLangObject_value_data){.v_float = strtod(value_str, NULL)}
        );  
      } break;  

      case NOX_VALUE_TRUE: {  
        value = NoxLang_value_create(
          NOX_BOOL_VALUE, 
          (NoxLangObject_value_data){.v_bool = NOX_BOOL_TRUE}
        );  
      } break;  

      case NOX_VALUE_FALSE: {  
        value = NoxLang_value_create(
          NOX_BOOL_VALUE, 
          (NoxLangObject_value_data){.v_bool = NOX_BOOL_FALSE}
        );  
      } break;
    }
  }

  if (value == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "EXECUTOR",
      "write_identifier",
      "'value' == NULL\n"
    );
    NOX_MEM_FREE(key);
    NOX_MEM_FREE(value_str);

    if (!c->diagnostic)
      { return NOX_BOOL_FALSE; }

    // Fallback at diagnostic mode
    key = NULL;
    value_str = NULL;
    // get_owner() calls strlen(key): rebuild the name after cleanup.
    const NoxObject_token* id_token =
      node->data.assignment.identifier->data.token;
    if (id_token != NULL) {
      key = (char*)NOX_MEM_ALLOC(id_token->length + 1);
      if (key != NULL) {
        memcpy(key, id_token->start, id_token->length);
        key[id_token->length] = '\0';
      }
    }
    // No key means no owner lookup; keep an empty lookup result.
    value = NoxLang_value_create(
      NOX_INVALID_VALUE,
      (NoxLangObject_value_data){.v_none = NOX_BOOL_TRUE}
    );
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "EXECUTOR",
    "write_identifier",
    "=== DEBUG DO NODE ATUAL ===\n"
  );
  NoxDebug_show_ast(c->node);
  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "EXECUTOR",
    "write_identifier",
    "===========================\n"
  );

  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "EXECUTOR",
    "write_identifier",
    "coletando variável na stack\n"
  );

  NoxObject_scope_stack_result find_res;
  if (key != NULL)
    { find_res = NoxScopeStack_get_owner(c, key); }
  else {
    // Empty lookup result: diagnostic mode could not rebuild the key.
    find_res.found = NOX_BOOL_FALSE;
    find_res.table = NULL;
    find_res.var = NULL;
  }

  NoxLangObject_variable* existing = find_res.var;
  Nox_BooleanType explicit_t =
    NOX_BOOL_FALSE;
  Nox_ValueType decl_type = NOX_NONE_VALUE;
  const NoxObject_token* t = 
    node->data.assignment.identifier->data.token;
  const NoxObject_token* v =
    NoxAST_get_first_token(node->data.assignment.value);
  
  if (v == NULL) v = t;

  if (existing != NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_VERIFY,
      "EXECUTOR",
      "write_identifier",
      "========== 'existing' var (needs 'draw' flag) ==========\n"
    );

    NoxDebug_show_var(existing);

    NOX_DEBUG_LOG(
      NOX_DEBUG_VERIFY,
      "EXECUTOR",
      "write_identifier",
      "========================================================\n"
    );
  }

  if (node->data.assignment.explicit_type &&
      existing != NULL &&
      existing->explicit_type) 
  {
    // REDEFINITION!
    /* 
    Declaração de uma variável já existente
    */

    NOX_DEBUG_LOG(
      NOX_DEBUG_INFO,
      "EXECUTOR",
      "write_identifier",
      "criando nota\n"
    );
    NoxObject_error_note* note = NULL;

    if (existing != NULL && 
        existing->declaration_token != NULL) {
      note = NoxError_create_note(
        "first declaration here:",
        existing->declaration_token->line,
        existing->declaration_token->column,
        0
      );

      NOX_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "EXECUTOR",
        "write_identifier",
        "nota criada: %p\n",
        (void*)note
      );
    }
    NOX_DEBUG_LOG(
      NOX_DEBUG_INFO,
      "EXECUTOR",
      "write_identifier",
      "criando erro de semântica\n"
    );
    if(!NoxExec_create_error(
      c,
      NOX_ERROR,
      NOX_ERROR_SEMANTIC, 
      note,
      v->line,
      1,
      0,
      "redeclaration of variable '%s'",
      key
    )) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_INFO,
        "EXECUTOR",
        "write_identifier",
        "falha ao criar erro\n"
      );
    }
    else {
      NOX_DEBUG_LOG(
        NOX_DEBUG_INFO,
        "EXECUTOR",
        "write_identifier",
        "erro criado\n"
      );
    }
    
    // Limpa o value novo que não vai ser usado
    if (!is_shared) {
        NoxLang_value_clear(value);
        NOX_MEM_FREE(value);
    }

    NOX_MEM_FREE(key);
    NOX_MEM_FREE(value_str);
    return NOX_BOOL_FALSE;
  }

  if (node->data.assignment.explicit_type) {
    explicit_t = NOX_BOOL_TRUE;
    decl_type = node->data.assignment.type;
  }
  else if (existing != NULL) {
    explicit_t = existing->explicit_type;
    decl_type = existing->declared_type;
  }

  if (
    explicit_t && 
    value->type != NOX_NULL_VALUE &&
    value->type != NOX_INVALID_VALUE &&
    decl_type != value->type
  ) {
    // MISMATCH!
    /*
    Variável com tipo declarado explicitamente recebendo
    atribuição de tipo diferente
    */
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "EXECUTOR",
      "write_identifier",
      "Mismatch de tipo: '%s' em variável de tipo '%s'\n",
      NoxDebug_value_type_name(value->type),
      NoxDebug_value_type_name(decl_type)
    );

    NOX_DEBUG_LOG(
      NOX_DEBUG_TRACE,
      "EXECUTOR",
      "write_identifier",
      "criando nota\n"
    );
    NoxObject_error_note* note = NULL;

    if (existing != NULL && 
        existing->declaration_token != NULL) {
      note = NoxError_create_note(
        "declared previously here:",
        existing->declaration_token->line,
        existing->declaration_token->column,
        existing->declaration_token->column +
          existing->declaration_token->length
      );

      NOX_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "EXECUTOR",
        "write_identifier",
        "nota criada: %p\n",
        (void*)note
      );
    }
    NOX_DEBUG_LOG(
      NOX_DEBUG_TRACE,
      "EXECUTOR",
      "write_identifier",
      "criando erro de tipo\n"
    );
    if(!NoxExec_create_error(
      c,
      NOX_ERROR,
      NOX_ERROR_TYPE, 
      note,
      v->line,
      v->column,
      0,
      "cannot assign type '%s' to fixed variable '%s' of type '%s'",
      NoxDebug_value_type_name_lower(value->type),
      key,
      NoxDebug_value_type_name_lower(decl_type)
    )) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "EXECUTOR",
        "write_identifier",
        "falha ao criar erro\n"
      );
    }
    else {
      NOX_DEBUG_LOG(
        NOX_DEBUG_INFO,
        "EXECUTOR",
        "write_identifier",
        "erro criado\n"
      );
    }
    
    // Limpa o value novo que não vai ser usado
    if (!is_shared) {
        NoxLang_value_clear(value);
        NOX_MEM_FREE(value);
    }

    NOX_MEM_FREE(key);
    NOX_MEM_FREE(value_str);
    return NOX_BOOL_FALSE;
  }

  const NoxObject_token* decl_token =
    (existing != NULL)
    ? existing->token
    : NULL;

  NOX_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "EXECUTOR",
    "write_identifier",
    "'decl_token=%p | type=%s | literal_type=%s\n",
    (void*)decl_token,
    NoxDebug_show_token_type(decl_token),
    (decl_token != NULL)
    ? NoxDebug_literal_type_name(decl_token->literal_type)
    : "NULL_TOKEN"
  );

  NoxLangObject_variable* new_var = NoxLang_create(
    key,
    value,
    explicit_t,
    decl_type,
    decl_token, t,
    NULL
  );

  if (new_var == NULL) {
      if (!is_shared) { NoxLang_value_clear(value); NOX_MEM_FREE(value); }
      NOX_MEM_FREE(key); NOX_MEM_FREE(value_str);
      return NOX_BOOL_FALSE;
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "EXECUTOR",
    "write_identifier",
    "gravando '%s' | explicito=%s | tipo=%s | token=%s\n",
    key,
    explicit_t ? "true" : "false",
    NoxDebug_value_type_name(value->type),
    NoxDebug_show_token(
      NoxAST_get_first_token(node->data.assignment.identifier)
    )
  );

  Nox_BooleanType inserted =
    NoxHashTable_insert(
      (find_res.found) ? find_res.table : c->table,
      new_var
    );
  
  NoxDebug_show_var(new_var);

  /*
  A tabela faz sua própria cópia; 'new_var' e os temporários
  continuam com esta função mesmo se insert falhar. Um único
  caminho de cleanup evita double-free.
  */
  NoxLang_free(new_var);
  
  if (!is_shared) {
      NoxLang_value_clear(value);
      NOX_MEM_FREE(value);
  }

  NOX_MEM_FREE(value_str);
  NOX_MEM_FREE(key);

  return inserted;
}


static inline Nox_BooleanType
  NoxExec_process_node(
    NoxObject_exec_context* c,
    NoxObject_AST_node* node
  );

static inline Nox_BooleanType
NoxExec_process_statement_array(
  NoxObject_exec_context* c,
  NoxObject_dynamic_array* statements
) {
  if (!NoxExec_context_is_valid(c))
    { return NOX_BOOL_FALSE; }

  if (statements == NULL)
    { return NOX_BOOL_FALSE; }
  if (!NoxDynaArr_is_valid(statements))
    { return NOX_BOOL_FALSE; }

  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "EXECUTOR",
    "process_statement_array",
    "Processing %zu statements\n",
    statements->count
  );

  for (size_t i = 0; i < statements->count; i++) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_TRACE,
      "EXECUTOR",
      "process_statement_array",
      "Statement %zu/%zu\n",
      i + 1, statements->count
    );

    if (c->flow != NOX_FLOW_NONE) break;

    NoxObject_AST_node* node =
      *(NoxObject_AST_node**)NoxDynaArr_get(
        statements, i
      );

    if (node == NULL) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "EXECUTOR",
        "process_statement_array",
        "Statement at index %zu is NULL\n",
        i
      );
      if (!c->diagnostic)
        { return NOX_BOOL_FALSE; }
      continue;
    }

    NOX_DEBUG_LOG(
      NOX_DEBUG_VERIFY,
      "EXECUTOR",
      "process_statement_array",
      "node %zu/%zu = %s\n",
      i + 1, statements->count,
      NoxDebug_show_ast_type(node)
    );

    if (!NoxExec_process_node(c, node)) { 
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "EXECUTOR",
        "process_statement_array",
        "Failed to execute statement at index %zu\n",
        i
      );

      if (!c->diagnostic)
        { return NOX_BOOL_FALSE; }
    }
  }

  return NOX_BOOL_TRUE;
}


static inline Nox_BooleanType
NoxExec_process_while(NoxObject_exec_context* c);

static inline Nox_BooleanType
NoxExec_process_node(
  NoxObject_exec_context *c,
  NoxObject_AST_node *node
) {
  if (!NoxExec_context_is_valid(c))
    { return NOX_BOOL_FALSE; }

  if (node == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "EXECUTOR",
      "process_node",
      "Cannot process NULL node\n"
    );
    return NOX_BOOL_FALSE;
  }

  c->node = node;

  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "EXECUTOR",
    "process_node",
    "Processing node: %s\n",
    NoxDebug_show_ast_type(node)
  );

  switch (node->type) {
    case NOX_AST_BREAK: {
      c->flow = NOX_FLOW_BREAK;
      return NOX_BOOL_TRUE;
    }

    case NOX_AST_CONTINUE: {
      c->flow = NOX_FLOW_CONTINUE;
      return NOX_BOOL_TRUE;
    }


    case NOX_AST_ASSIGNMENT:
      return NoxExec_write_identifier(c);

    case NOX_AST_BINARY:
      NOX_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "EXECUTOR",
        "process_node",
        "binary op=%s\n",
        NoxDebug_show_ast_operator(node->data.binary.op)
      );
      return
        (NoxExec_calculate(c).status == NOX_CALC_OK)
        ? NOX_BOOL_TRUE
        : NOX_BOOL_FALSE;

    case NOX_AST_BLOCK: {
      NOX_DEBUG_LOG(
        NOX_DEBUG_INFO,
        "EXECUTOR",
        "process_node",
        "criando hashtable local\n"
      );
      /*
      Pega uma tabela da pool (ou cria uma nova já
      com a chave compartilhada do context).
      */
      NoxObject_hash_table* table =
        NoxScopeStack_acquire(c);

      if (table == NULL) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "EXECUTOR",
          "process_node",
          "falha ao criar hashtable local\n"
        );

        return NOX_BOOL_FALSE;
      }

      NOX_DEBUG_LOG(
        NOX_DEBUG_INFO,
        "EXECUTOR",
        "process_node",
        "adicionando hashtable local na stack\n"
      );

      if (!NoxScopeStack_push(
        c,
        table
      )) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "EXECUTOR",
          "process_node",
          "falha ao adicionar hashtable na stack\n"
        );

        NoxHashTable_free(table);
        return NOX_BOOL_FALSE;
      }

      NOX_DEBUG_LOG(
        NOX_DEBUG_INFO,
        "EXECUTOR",
        "process_node",
        "processando array de statements\n"
      );

      Nox_BooleanType ok =
        NoxExec_process_statement_array(
          c, c->node->data.block.statements
        );

        NOX_DEBUG_LOG(
        NOX_DEBUG_INFO,
        "EXECUTOR",
        "process_node",
        "removendo hashtable da stack\n"
      );

      if (!NoxScopeStack_pop(c)) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "EXECUTOR",
          "process_node",
          "falha ao remover hashtable da stack\n"
        );

        // DON'T free hashtable here: main.c already
        // releases it at the final of the program
        return NOX_BOOL_FALSE;
      }

      return ok;
    }

    case NOX_AST_IF: {
      if (node->data.if_statement.condition == NULL)
        { return NOX_BOOL_FALSE; }

      Nox_BooleanType result = 
        NOX_BOOL_FALSE;
      
      if (!NoxExec_eval_condition(
        c,
        node->data.if_statement.condition,
        &result
      )) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "EXECUTOR",
          "process_node",
          "condição não pode ser avaliada\n"
        );
        return NOX_BOOL_FALSE;
      }

      NOX_DEBUG_LOG(
        NOX_DEBUG_INFO,
        "EXECUTOR",
        "process_node",
        "criando hashtable local\n"
      );
      /*
      Pega uma tabela da pool (ou cria uma nova já
      com a chave compartilhada do context).
      */
      NoxObject_hash_table* table =
        NoxScopeStack_acquire(c);

      if (table == NULL) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "EXECUTOR",
          "process_node",
          "falha ao criar hashtable local\n"
        );

        return NOX_BOOL_FALSE;
      }

      NOX_DEBUG_LOG(
        NOX_DEBUG_INFO,
        "EXECUTOR",
        "process_node",
        "adicionando hashtable local na stack\n"
      );

      if (!NoxScopeStack_push(
        c,
        table
      )) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "EXECUTOR",
          "process_node",
          "falha ao adicionar hashtable na stack\n"
        );

        NoxHashTable_free(table);
        return NOX_BOOL_FALSE;
      }

      NOX_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "EXECUTOR",
        "process_node",
        "condicao=%s -> bool=%d | token=%s\n",
        NoxDebug_show_ast_type(
          node->data.if_statement.condition
        ),
        (int)result,
        NoxDebug_show_token(
          node->data.if_statement.if_token
        )
      );

      Nox_BooleanType ok =
        NOX_BOOL_FALSE;

      if (result) {
        // executa THEN
        ok = NoxExec_process_statement_array(
          c,
          node->data.if_statement.then_branch
        );
      }
      else if (
        node->data.if_statement.else_branch != NULL
      ) {
        // Executa ELSE se existir
        ok = NoxExec_process_statement_array(
          c,
          node->data.if_statement.else_branch
        );
      }
      else {
        // No else branch is a normal no-op, not an execution error.
        ok = NOX_BOOL_TRUE;
      }

      NOX_DEBUG_LOG(
        NOX_DEBUG_INFO,
        "EXECUTOR",
        "process_node",
        "removendo hashtable da stack\n"
      );

      if (!NoxScopeStack_pop(c)) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "EXECUTOR",
          "process_node",
          "falha ao remover hashtable da stack\n"
        );

        /*
        Não liberar 'table': o push deu certo, logo
        a stack ainda é dona. O cleanup final resolve.
        */
        return NOX_BOOL_FALSE;
      }

      return ok;
    }

    case NOX_AST_WHILE:
      return NoxExec_process_while(c);

    default: 
      NOX_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "EXECUTOR",
        "process_node",
        "Unknown node: %s",
        NoxDebug_show_ast_type(node)
      );
      return NOX_BOOL_FALSE;
  }
}


static inline Nox_BooleanType
NoxExec_process_while(NoxObject_exec_context* c)
{
  NOX_DEBUG_LOG(NOX_DEBUG_INFO, "EXECUTOR", "process_while", "Iniciado\n");
  if (!NoxExec_context_is_valid(c))
  {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "EXECUTOR",
      "process_while",
      "contexto inválido\n"
    );
    return NOX_BOOL_FALSE;
  }

  NoxObject_AST_node* node = c->node;
  NoxObject_AST_node* cond = node->data.while_statement.condition;

  while (1) {
    Nox_BooleanType scope_pushed =
      NOX_BOOL_FALSE;

    Nox_BooleanType b =
      NOX_BOOL_FALSE;

    if (!NoxExec_eval_condition(c, cond, &b)) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "EXECUTOR",
        "process_while",
        "eval_condition retornou falso\n"
      );

      return NOX_BOOL_FALSE;
    }

    if (!b) {
      // No scope was pushed yet: popping here would unbalance the stack.
      return NOX_BOOL_TRUE;
    }

    NOX_DEBUG_LOG(
      NOX_DEBUG_INFO,
      "EXECUTOR",
      "process_while",
      "criando hashtable local\n"
    );
    /*
    Pega uma tabela da pool (ou cria uma nova já
    com a chave compartilhada do context).
    */
    NoxObject_hash_table* table =
      NoxScopeStack_acquire(c);

    if (table == NULL) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "EXECUTOR",
        "process_while",
        "falha ao criar hashtable local\n"
      );

      return NOX_BOOL_FALSE;
    }

    NOX_DEBUG_LOG(
      NOX_DEBUG_INFO,
      "EXECUTOR",
      "process_while",
      "adicionando hashtable local na stack\n"
    );

    if (!NoxScopeStack_push(
      c,
      table
    )) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "EXECUTOR",
        "process_while",
        "falha ao adicionar hashtable na stack\n"
      );

      NoxHashTable_free(table);
      return NOX_BOOL_FALSE;
    }
    // The stack owns 'table' only after a successful push.
    scope_pushed = NOX_BOOL_TRUE;

    if (!NoxExec_process_statement_array(
      c, node->data.while_statement.body
    )) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "EXECUTOR",
        "process_while",
        "process_statement_array retornou falso\n"
      );

      /*
      Não liberar 'table': o push deu certo e a stack
      ainda é dona. O cleanup final faz o free.
      */
      if (scope_pushed)
        { (void)NoxScopeStack_pop(c); }
      return NOX_BOOL_FALSE;
    }

    Nox_ExecFlow flow = c->flow;
    c->flow = NOX_FLOW_NONE;

    if (scope_pushed)
      { (void)NoxScopeStack_pop(c); }

    if (flow == NOX_FLOW_BREAK) {
      return NOX_BOOL_TRUE;
    }
  }
}


static inline Nox_BooleanType
NoxExec_process_single(NoxObject_exec_context* c, size_t index) 
{
  NOX_DEBUG_LOG(NOX_DEBUG_INFO, "EXECUTOR", "process_single", "Iniciado\n");
  if (!NoxExec_context_is_valid(c))
    { NOX_DEBUG_LOG(NOX_DEBUG_FATAL, "EXECUTOR", "process_single", "Contexto inválido\n");
      return NOX_BOOL_FALSE; }

  NoxObject_AST_node* node = *(NoxObject_AST_node**)\
    NoxDynaArr_get(c->program->statements, index);
  if (node == NULL) {
    NOX_DEBUG_LOG(NOX_DEBUG_FATAL, "EXECUTOR", "process_single", "Nó da AST é NULL\n");
    return NOX_BOOL_FALSE;
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "EXECUTOR",
    "process_single",
    "index=%zu | node=%s\n",
    index, NoxDebug_show_ast_type(node)
  );

  c->index = index;

  return NoxExec_process_node(c, node);
}



static inline Nox_BooleanType
  NoxExec_process_all(NoxObject_exec_context* c) 
{
  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "EXECUTOR",
    "process_all",
    "Iniciado\n"
  );

  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "EXECUTOR",
    "process_all",
    "Entrando no loop principal\n"
  );

  while (c->index < c->program->statements->count) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_TRACE,
      "EXECUTOR",
      "process_all",
      "index=%zu/%zu\n",
      c->index, c->program->statements->count
    );
    NOX_DEBUG_LOG(
      NOX_DEBUG_INFO,
      "EXECUTOR",
      "process_all",
      "executando 'process_single'\n"
    );
    if (!NoxExec_process_single(c, c->index)) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "EXECUTOR",
        "process_all",
        "'process_single' retornou FALSE\n"
      );
      if (!c->diagnostic)
        { return NOX_BOOL_FALSE; }
    }

    c->index++;
  }

  return NOX_BOOL_TRUE;
}