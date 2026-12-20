#pragma once

#include "../error/error_aux.h"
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
#include "executor_calc.h"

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
        "variable \"%.*s\" not declared",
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
        "variable \"%.*s\" not declared",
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
      "conditional expression requires \"else\""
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
          "use of undefined identifier \"%.*s\"",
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
      "redeclaration of variable \"%s\"",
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
    value->type != NOX_NONE_VALUE &&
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
      "cannot assign type %s to fixed variable \"%s\" of type %s",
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