#pragma once

#include "../error.h"
#include "../error/error_aux.h"
#include "../error/error_registry.h"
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
          "cannot use typename \"%s\" in conditional expression", 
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
          "identifier \"%s\" not declared", 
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
          "\"%s\" not a number", 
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
        "use of undefined identifier \"%s\"",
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
          "%s cannot be converted to bool",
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
          "\"%s\" cannot be converted to bool",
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