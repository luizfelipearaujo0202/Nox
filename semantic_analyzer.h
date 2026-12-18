#pragma once

#include "dynamic_array.h"
#include "debug.h"
#include "globals.h"

#include "error/error_structures.h"

#include "structures/ast_structures.h"
#include "structures/semantic_structures.h"
#include "structures/structures.h"

#include "semantic_analyzer/semantic_analyzer_aux.h"
#include "semantic_analyzer/semantic_analyzer_control.h"
#include "semantic_analyzer/semantic_analyzer_eval.h"

#include "var/var.h"

#include <stddef.h>
#include <stdlib.h>

/* Global context for all the analyzer */
NoxObject_semantic_context* NOX_SEMANTIC_CTX = NULL;

/*=======================================
=========== ANALYSIS FUNCTIONS ==========
=======================================*/

/*------------------------------------------------------
~~ brief ~~

Functions in this category are prefixed with 'analyze'
and are responsible for semantically analyzing specific
AST nodes.
Each function specializes in a particular AST node type.
------------------------------------------------------*/

/* -- Forward declaration for visit function use -- */
static inline NoxObject_semantic_visit_result
  NoxSemantic_visit
  (const NoxObject_AST_node* node);
/* ------------------------------------------------ */

static inline NoxObject_semantic_visit_result
  NoxSemantic_analyze_identifier
  (const NoxObject_AST_node* node) {
  
  NoxObject_semantic_visit_result res;
  memset(
    &res.eval,
    0,
    sizeof(res.eval)
  );

  res.type = node->type;
  res.type_inferred = NOX_INVALID_VALUE;
  res.data.token = NOX_BOOL_FALSE;

  if (node == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node = NULL\n"
    );

    res.eval.had_fatal = NOX_BOOL_TRUE;
    return res;
  }

  if (node->type != NOX_AST_IDENTIFIER) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "análise de identificador AST inválida (%s)\n",
      NoxDebug_show_ast_type(node)
    );

    res.eval.had_fatal = NOX_BOOL_TRUE;
    return res;
  }

  const NoxObject_token* t = node->data.token;

  if (t == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "identifier token = NULL\n"
    );

    res.eval.had_fatal = NOX_BOOL_TRUE;
    return res;
  }

  /* Nomes de tipo não são valores */
  if (NoxSemantic_token_equals(t, "bool") ||
      NoxSemantic_token_equals(t, "int") ||
      NoxSemantic_token_equals(t, "float") ||
      NoxSemantic_token_equals(t, "str")) {
    if (!NoxSemantic_create_error(
      NOX_ERROR, NOX_ERROR_SEMANTIC,
      NULL,
      t->line, t->column, t->column + t->length,
      "cannot use typename '%.*s' in conditional expression",
      (int)t->length, t->start
    )) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "falha ao criar erro de typename usado como valor\n"
      );
    }

    res.data.token = NOX_BOOL_TRUE;
    return res;
  }

  NoxObject_semantic_search_result search =
    NoxSemantic_scope_resolve((NoxObject_token*)t);

  if (search.had_fatal) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "fatal detectado em 'scope_resolve'\n"
    );

    res.eval.had_fatal = NOX_BOOL_TRUE;
    return res;
  }

  res.data.token = NOX_BOOL_TRUE;

  if (!search.found) {
    if (!NoxSemantic_create_error(
      NOX_ERROR, NOX_ERROR_SEMANTIC,
      NULL,
      t->line, t->column, t->column + t->length,
      "identifier '%.*s' not declared",
      (int)t->length, t->start
    )) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "falha ao criar erro 'identifier not declared'\n"
      );
    }

    res.type_inferred = NOX_INVALID_VALUE;
    return res;
  }

  res.type_inferred = search.symbol->declared_type;
  res.eval.result = NOX_BOOL_TRUE;
  return res;
}


/* ---------- Binary Analysis ---------- */
static inline NoxObject_semantic_visit_result
  NoxSemantic_analyze_binary
  (const NoxObject_AST_node* node) {

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "iniciado\n"
  );

  NoxObject_semantic_visit_result eval;
  memset(
    &eval.eval,
    0,
    sizeof(eval.eval)
  );
  eval.eval.had_fatal = NOX_BOOL_TRUE;

  memset(
    &eval.data.binary,
    0,
    sizeof(eval.data.binary)
  );

  if (!NoxSemantic_self_evaluation(__func__, NOX_BOOL_TRUE))
  { return eval; }

  if (node == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node = NULL\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    // fatal = true
    // result = false
    return eval;
  }

  if (node->type != NOX_AST_BINARY) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node->type != NOX_AST_BINARY\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    // fatal = true
    // result = false
    return eval;
  }

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "left=%s | right=%s\n",
    node->data.binary.left == NULL ? "NULL" : "ok",
    node->data.binary.right == NULL ? "NULL" : "ok"
  );

  const NoxObject_token* left_token =
    NoxAST_get_first_token(node->data.binary.left);
  const NoxObject_token* right_token =
    NoxAST_get_first_token(node->data.binary.right);

  if (
    (
      node->data.binary.left == NULL ||
      left_token == NULL
    ) || (
      node->data.binary.right == NULL ||
      right_token == NULL
    )
  ) {
    if (node->data.binary.left == NULL ||
        left_token == NULL) {
      const char* null_msg = 
        node->data.binary.left == NULL
        ? "node" : "token";

      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "left %s = NULL\n",
        null_msg
      );

      eval.data.binary.left.had_fatal = NOX_BOOL_TRUE;
      eval.data.binary.left.result = NOX_BOOL_FALSE;
    }
    else {
      const char* null_msg =
        node->data.binary.right == NULL
        ? "node" : "token";

      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "right %s = NULL\n",
        null_msg
      );

      eval.data.binary.right.had_fatal = NOX_BOOL_TRUE;
      // binary.right.result = false
    }

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    // fatal = true
    // result = false
    return eval;
  }

  eval.eval.had_fatal = NOX_BOOL_FALSE;

  const Nox_ASTOperator op = 
    node->data.binary.op;

  // Desvio lógico para AND e OR
  if (op == NOX_AST_AND || op == NOX_AST_OR) {
    NoxObject_semantic_result left =
      NoxSemantic_evaluate_condition
      (node->data.binary.left);

    NoxObject_semantic_result right =
      NoxSemantic_evaluate_condition
      (node->data.binary.right);

    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_VERIFY,
      "left=(fatal:%s|res=%s) | right=(fatal:%s|res=%s)\n",
      left.had_fatal ? "TRUE" : "false",
      left.result ? "true" : "FALSE",

      right.had_fatal ? "TRUE" : "false",
      right.result ? "true" : "FALSE"
    );

    if (left.had_fatal || right.had_fatal) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "propagation: '%s' retornou fatal\n",
        left.had_fatal && right.had_fatal ? "right' e 'left"
        : left.had_fatal 
        ? "left" : "right"
      );

      NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;

      if (left.had_fatal) {
        eval.data.binary.left.had_fatal = NOX_BOOL_TRUE;
      }
      else {
        eval.data.binary.right.had_fatal = NOX_BOOL_TRUE;
      }

      // result = false
      eval.eval.had_fatal = NOX_BOOL_TRUE;
      return eval;
    }
  }

  // Desvio para comparação de strings e nulls
  Nox_BooleanType is_left_string_or_null_literal =
  (
    node->data.binary.left->type == NOX_AST_LITERAL &&
    (
      left_token->literal_type ==
        NOX_VALUE_STRING_LITERAL ||
      left_token->literal_type ==
        NOX_VALUE_NULL_LITERAL
    )
  ) ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

  Nox_BooleanType is_right_string_or_null_literal =
  (
    node->data.binary.right->type == NOX_AST_LITERAL &&
    (
      right_token->literal_type ==
        NOX_VALUE_STRING_LITERAL ||
      right_token->literal_type ==
        NOX_VALUE_NULL_LITERAL
    )
  ) ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

  if (is_left_string_or_null_literal &&
      is_right_string_or_null_literal) {

    Nox_BooleanType is_left_string_literal =
      (left_token->literal_type ==
        NOX_VALUE_STRING_LITERAL)
      ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

    Nox_BooleanType is_right_string_literal =
      (right_token->literal_type ==
        NOX_VALUE_STRING_LITERAL)
      ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

    if (!is_left_string_literal &&
        !is_right_string_literal) {

      if (!NoxSemantic_create_error(
        NOX_WARNING, NOX_ERROR_WARNING,
        NULL,
        left_token->line,
        left_token->column, 
        right_token->column + right_token->length,
        "self-comparison always evaluates to true"
      )) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "falha ao criar aviso 'self-comparison always evaluates to true'\n"
        );

        NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;

        // result = false
        eval.eval.had_fatal = NOX_BOOL_TRUE;
      }
      return eval;
    }

    else if (
      !(
        is_left_string_literal &&
        is_right_string_literal
      ) &&
      (
        is_left_string_literal || 
        is_right_string_literal
      )
    ) {
      const NoxObject_token* t =
        (is_left_string_literal)
        ? left_token : right_token;

      if (!NoxSemantic_create_error(
        NOX_WARNING, NOX_ERROR_WARNING,
        NULL,
        t->line,
        t->column, t->column + t->length,
        "comparison between literal string ('%.*s') and null always evaluates to false",
        (int)t->length, t->start
      )) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "falha ao criar aviso 'comparison between literal string (...) and null always evaluates to false'\n"
        );

        NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;

        // result = false
        eval.eval.had_fatal = NOX_BOOL_TRUE;
      }

      return eval;
    }

    // only strings
    if (op != NOX_AST_EQUAL && op != NOX_AST_NOT_EQUAL) {
      const Nox_ASTOperator op_structs[4] = {
        NOX_AST_GREATER,
        NOX_AST_GREATER_EQUAL,
        NOX_AST_LESS,
        NOX_AST_LESS_EQUAL
      };
      const char* op_strs[4] = {
        ">", ">=",
        "<", "<="
      };

      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "op_token=%s",
        (node->data.binary.op_token) == NULL ? "NULL" : "ok"
      );

      if (node->data.binary.op_token != NULL) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_VERIFY,
          "","",
          " | start=%s | line=%zu | c_st=%zu | len=%zu",
          node->data.binary.op_token->start == NULL ? "NULL" : "ok",
          node->data.binary.op_token->line,
          node->data.binary.op_token->column,
          node->data.binary.op_token->length
        );
      }
      else {
        return eval;
      }

      NOX_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "", "", "\n"
      );

      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "operator=%s\n",
        NoxDebug_show_ast_operator(op)
      );

      for (int i = 0; i < 4; i++) {
        if (op_structs[i] == op) {
          if (!NoxSemantic_create_error(
            NOX_ERROR, NOX_ERROR_SEMANTIC,
            NULL,
            node->data.binary.op_token->line,
            node->data.binary.op_token->column,
            node->data.binary.op_token->column +
              node->data.binary.op_token->length,
            "operator '%s' cannot be used to compare strings",
            op_strs[i]
          )) {
            NOX_SEMANTIC_DEBUG_LOG(
              NOX_DEBUG_FATAL,
              "falha ao criar erro 'operator '%s' cannot be used to compare strings'\n",
              op_strs[i]
            );

            NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;

            // result = false
            eval.eval.had_fatal = NOX_BOOL_TRUE;
          }
          else {
            NOX_SEMANTIC_DEBUG_LOG(
              NOX_DEBUG_INFO,
              "erro 'operator '%s' cannot be used to compare strings' criado\n",
              op_strs[i]
            );
          }
          return eval;
        }
      }
    }

    return eval;
  }
  else if (
    is_left_string_or_null_literal ||
    is_right_string_or_null_literal
  ) {
    Nox_BooleanType is_left_value_null =
      NoxSemantic_get_type(node->data.binary.left)
      == NOX_NULL_VALUE
      ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

    Nox_BooleanType is_right_value_null =
      NoxSemantic_get_type(node->data.binary.right)
      == NOX_NULL_VALUE
      ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

    if (is_left_value_null && is_right_value_null) {
      if (!NoxSemantic_create_error(
        NOX_WARNING, NOX_ERROR_WARNING,
        NULL,
        left_token->line,
        left_token->column, 
        right_token->column + right_token->length,
        "self-comparison always evaluates to true"
      )) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "falha ao criar aviso 'self-comparison always evaluates to true'\n"
        );

        NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;

        // result = false
        eval.eval.had_fatal = NOX_BOOL_TRUE;
      }

      return eval;
    }

    else {
      const NoxObject_token* token =
        is_left_value_null
        ? right_token
        : left_token;

      Nox_ValueType token_t = NOX_NONE_VALUE;

      NoxObject_error_note* note = NULL;

      if (token->type == NOX_IDENTIFIER) {
        NoxObject_semantic_search_result sr =
          NoxSemantic_scope_resolve(token);

        if (sr.had_fatal) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_FATAL,
            "propagation: fatal retornado de 'scope_resolve'\n"
          );

          eval.eval.had_fatal = NOX_BOOL_TRUE;
          return eval;
        }

        if (!sr.found) {
          if (!NoxSemantic_create_error(
            NOX_ERROR, NOX_ERROR_SEMANTIC,
            NULL,
            token->line,
            token->column,
            token->column + token->length,
            "use of undeclared identifier '%.*s'",
            (int)token->length, token->start
          )) {
            NOX_SEMANTIC_DEBUG_LOG(
              NOX_DEBUG_FATAL,
              "falha ao criar erro \
              'use of undeclared identifier '%.*s'\n",
              (int)token->length, token->start
            );

            NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;

            // result = false
            eval.eval.had_fatal = NOX_BOOL_TRUE;
          }

          return eval;
        }

        note = NoxError_create_note(
          "declared before here:",
          sr.symbol->declaration_token->line,
          sr.symbol->declaration_token->column,
          sr.symbol->declaration_token->column + 
            sr.symbol->declaration_token->length
        );

        if (note == NULL) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "falha ao criar nota 'declared before here'\n"
          );
        }

        token_t = sr.symbol->declared_type;
      }

      // Literal token -> convert LiteralType to ValueType
      else {
        switch(token->literal_type) {
          case NOX_VALUE_NONE:
            token_t = NOX_NONE_VALUE; break;

          case NOX_VALUE_STRING_LITERAL:
            token_t = NOX_STRING_VALUE; break;

          case NOX_VALUE_INT_LITERAL:
            token_t = NOX_INT_VALUE; break;

          case NOX_VALUE_FLOAT_LITERAL:
            token_t = NOX_FLOAT_VALUE; break;

          case NOX_VALUE_TRUE:
          case NOX_VALUE_FALSE:
            token_t = NOX_BOOL_VALUE; break;

          default: break;
        }
      }


      if (!NoxSemantic_create_error(
        NOX_WARNING, NOX_ERROR_WARNING,
        note,
        token->line, token->column,
        token->column + token->length,
        "comparison between '%s' and null always evaluates to false",
        NoxDebug_value_type_name_lower(token_t)
      )) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "falha ao criar erro \
          'comparison between '%s' and null always evaluates to false'\n",
          NoxDebug_literal_type_name_lower(token->literal_type)
        );

        NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;

        // result = false
        eval.eval.had_fatal = NOX_BOOL_TRUE;
      }
    }

    return eval;
  }

  eval.eval.result = NOX_BOOL_TRUE;
  eval.data.binary.left.result = NOX_BOOL_TRUE;
  eval.data.binary.right.result = NOX_BOOL_TRUE;
  eval.data.binary.op = NOX_BOOL_TRUE;
  return eval;
}

/* ------------------------------------- */


static inline NoxObject_semantic_visit_result
  NoxSemantic_analyze_assignment
  (const NoxObject_AST_node* node) {
  NoxObject_semantic_visit_result res;

  NoxObject_AST_node* ident =
    node->data.assignment.identifier;
  NoxObject_AST_node* value =
    node->data.assignment.value;

  if (
    ident == NULL ||
    value == NULL ||
    ident->type != NOX_AST_IDENTIFIER ||
    ident->data.token == NULL
  ) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "assignment com LHS/RHS inválido\n"
    );

    res.eval.had_fatal = NOX_BOOL_TRUE;
    return res;
  }

  /* LHS não é "uso": não dispara undeclared.
  Resolve só pra saber se já existe e qual o tipo. */
  NoxObject_semantic_search_result search =
    NoxSemantic_scope_resolve(ident->data.token);

  if (search.had_fatal) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "fatal detectado em 'scope_resolve' no LHS\n"
    );

    res.eval.had_fatal = NOX_BOOL_TRUE;
    return res;
  }

  res.data.assignment.identifier.had_fatal =
    NOX_BOOL_FALSE;
  res.data.assignment.identifier.result =
    NOX_BOOL_TRUE;

  res.data.assignment.identifier_type =
    search.found
    ? search.symbol->declared_type
    : NOX_NONE_VALUE;

  /* Avalia o lado direito */
  NoxObject_semantic_visit_result value_eval =
    NoxSemantic_visit(value);

  res.data.assignment.value = value_eval.eval;

  if (value_eval.eval.had_fatal) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "fatal detectado em assignment.value\n"
    );

    res.eval.had_fatal = NOX_BOOL_TRUE;
    return res;
  }

  Nox_BooleanType ok = value_eval.eval.result;
  Nox_ValueType value_type = value_eval.type_inferred;

  if (value_type == NOX_NONE_VALUE ||
      value_type == NOX_INVALID_VALUE) {
    value_type = NoxSemantic_get_type(value);
  }

  /*
  Alvo é fixo se este assignment tem '| tipo |'
  ou se o símbolo existente já foi declarado
  com tipo explícito.
  */
  Nox_BooleanType target_is_fixed =
    node->data.assignment.explicit_type ||
    (search.found && search.symbol->explicit_type)
    ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

  Nox_ValueType target_type =
    node->data.assignment.explicit_type
    ? node->data.assignment.type
    : (search.found
      ? search.symbol->declared_type
      : NOX_NONE_VALUE);

  if (
    target_is_fixed &&
    value_type != NOX_INVALID_VALUE &&
    value_type != NOX_NONE_VALUE &&
    value_type != target_type
  ) {
    const NoxObject_token* err_token =
      NoxAST_get_first_token(value);

    if (err_token == NULL)
      { err_token = ident->data.token; }

    NoxObject_error_note* note = NULL;

    if (search.found &&
        search.symbol->declaration_token != NULL) {
      note = NoxError_create_note(
        "declared previously here:",
        search.symbol->declaration_token->line,
        search.symbol->declaration_token->column,
        search.symbol->declaration_token->column +
          search.symbol->declaration_token->length
      );
    }

    if (!NoxSemantic_create_error(
      NOX_ERROR, NOX_ERROR_TYPE,
      note,
      err_token->line,
      err_token->column,
      err_token->column + err_token->length,
      "cannot assign type '%s' to variable '%.*s' of type '%s'",
      NoxDebug_value_type_name_lower(value_type),
      (int)ident->data.token->length,
      ident->data.token->start,
      NoxDebug_value_type_name_lower(target_type)
    )) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "falha ao criar erro de mismatch de tipo\n"
      );
    }

    ok = NOX_BOOL_FALSE;
  }

  /* Declara/atualiza o símbolo no escopo atual */
  Nox_ValueType decl_type =
    node->data.assignment.explicit_type
    ? node->data.assignment.type
    : value_type;

  NoxObject_semantic_declaration_result decl =
    NoxSemantic_scope_declare(
      ident->data.token,
      ident->data.token,
      decl_type,
      node->data.assignment.explicit_type
    );

  if (decl.had_fatal) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "fatal detectado em 'scope_declare'\n"
    );

    res.eval.had_fatal = NOX_BOOL_TRUE;
    return res;
  }

  if (decl.status == NOX_DECL_RES_REDECLARED)
    { ok = NOX_BOOL_FALSE; }

  /*
  Variável sem tipo explícito guarda o tipo
  inferido no próprio símbolo, pra próximas
  expressões conseguirem resolver.
  */
  if (decl.symbol != NULL &&
      !decl.symbol->explicit_type &&
      value_type != NOX_INVALID_VALUE &&
      value_type != NOX_NONE_VALUE) {
    decl.symbol->declared_type = value_type;
  }

  res.type_inferred =
    node->data.assignment.explicit_type
    ? node->data.assignment.type
    : value_type;

  res.eval.result = ok;
  return res;
}


/*=========================================
========= AUXILIAR VISIT FUNCTION =========
=========================================*/

/*------------------------------------------------------
~~ brief ~~

Visit function is responsible for recursively analyzing
each AST node and performing semantic validation.
------------------------------------------------------*/

/* Entra/sai de um escopo filho do topo atual.
Usado por block, if e while.                */
static inline Nox_BooleanType
  NoxSemantic_scope_enter(void) {
  if (NOX_SEMANTIC_CTX == NULL)
    { return NOX_BOOL_FALSE; }

  NoxObject_semantic_scope* top =
    NoxSemantic_scope_top();

  if (top == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "top = NULL\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    return NOX_BOOL_FALSE;
  }

  NoxObject_semantic_scope* sc =
    NoxSemantic_scope_create(top, top->depth + 1);

  if (sc == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "falha ao criar escopo\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    return NOX_BOOL_FALSE;
  }

  if (!NoxSemantic_scope_push(sc)) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "falha no push\n"
    );

    NoxDynaArr_free(sc->symbols);
    NOX_MEM_FREE(sc);

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    return NOX_BOOL_FALSE;
  }

  return NOX_BOOL_TRUE;
}

static inline void
  NoxSemantic_scope_leave(void) {
  if (NOX_SEMANTIC_CTX == NULL) return;

  if (!NoxSemantic_scope_pop()) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "falha no pop\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
  }
}

static inline NoxObject_semantic_visit_result
  NoxSemantic_visit
  (const NoxObject_AST_node* node) {
  NoxObject_semantic_visit_result res;
  memset(&res, 0, sizeof(res));
  res.eval.result = NOX_BOOL_FALSE;
  res.eval.had_fatal = NOX_BOOL_FALSE;
  res.type_inferred = NOX_NONE_VALUE;

  if (node == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node = NULL\n"
    );

    // res.eval.result = false
    res.eval.had_fatal = NOX_BOOL_TRUE;
    return res;
  }

  res.type = node->type;

  switch (node->type) {
    // --IDENTIFIER--LITERAL--BREAK--CONTINUE--
    // ----------------BREAK / CONTINUE----------------
    case NOX_AST_CONTINUE: // fall-through
    case NOX_AST_BREAK: {
      if (node->data.token == NULL) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "%s token = NULL\n",
          NoxDebug_show_ast_type(node)
        );

        res.eval.had_fatal = NOX_BOOL_TRUE;
        return res;
      }

      if (NOX_SEMANTIC_CTX != NULL &&
          NOX_SEMANTIC_CTX->loop_depth == 0) {
        if (!NoxSemantic_create_error(
          NOX_ERROR, NOX_ERROR_SEMANTIC,
          NULL,
          node->data.token->line,
          node->data.token->column,
          node->data.token->column +
            node->data.token->length,
          "'%.*s' used outside of a loop",
          (int)node->data.token->length,
          node->data.token->start
        )) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_FATAL,
            "falha ao criar erro de '%s' fora de loop\n",
            NoxDebug_show_ast_type(node)
          );
        }

        res.eval.result = NOX_BOOL_FALSE;
      }
      else {
        res.eval.result = NOX_BOOL_TRUE;
      }

      res.data.token = NOX_BOOL_TRUE;
      return res;
    }

    // ------------------LITERAL-----------------
    case NOX_AST_LITERAL: {
      if (node->data.token == NULL) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "literal token = NULL\n"
        );

        res.eval.had_fatal = NOX_BOOL_TRUE;
        return res;
      }

      res.data.token = NOX_BOOL_TRUE;
      res.type_inferred = NoxSemantic_get_type(node);
      res.eval.result = NOX_BOOL_TRUE;
      return res;
    }

    // ----------------IDENTIFIER----------------
    case NOX_AST_IDENTIFIER: {
      const NoxObject_token* t = node->data.token;

      if (t == NULL) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "identifier token = NULL\n"
        );

        res.eval.had_fatal = NOX_BOOL_TRUE;
        return res;
      }

      /* Nomes de tipo não são valores */
      if (NoxSemantic_token_equals(t, "bool") ||
          NoxSemantic_token_equals(t, "int") ||
          NoxSemantic_token_equals(t, "float") ||
          NoxSemantic_token_equals(t, "str")) {
        if (!NoxSemantic_create_error(
          NOX_ERROR, NOX_ERROR_SEMANTIC,
          NULL,
          t->line, t->column, t->column + t->length,
          "cannot use typename '%.*s' in conditional expression",
          (int)t->length, t->start
        )) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_FATAL,
            "falha ao criar erro de typename usado como valor\n"
          );
        }

        res.data.token = NOX_BOOL_TRUE;
        res.type_inferred = NOX_INVALID_VALUE;
        res.eval.result = NOX_BOOL_FALSE;
        return res;
      }

      NoxObject_semantic_search_result search =
        NoxSemantic_scope_resolve(t);

      if (search.had_fatal) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "fatal detectado em 'scope_resolve'\n"
        );

        res.eval.had_fatal = NOX_BOOL_TRUE;
        return res;
      }

      res.data.token = NOX_BOOL_TRUE;

      if (!search.found) {
        if (!NoxSemantic_create_error(
          NOX_ERROR, NOX_ERROR_SEMANTIC,
          NULL,
          t->line, t->column, t->column + t->length,
          "identifier '%.*s' not declared",
          (int)t->length, t->start
        )) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_FATAL,
            "falha ao criar erro 'identifier not declared'\n"
          );
        }

        res.type_inferred = NOX_INVALID_VALUE;
        res.eval.result = NOX_BOOL_FALSE;
        return res;
      }

      res.type_inferred = search.symbol->declared_type;
      res.eval.result = NOX_BOOL_TRUE;
      return res;
    }

    // -----------------BINARY-----------------
    case NOX_AST_BINARY: {
      return NoxSemantic_analyze_binary(node);
    }

    // -----------------UNARY-----------------
    case NOX_AST_UNARY: {
      // token evaluation
      Nox_BooleanType token =
        node->data.unary.token != NULL
        ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

      // operation evaluation
      NoxObject_semantic_visit_result operation_eval =
        NoxSemantic_visit(node->data.unary.operation);

      res.data.unary.operation = operation_eval.eval;
      res.data.unary.token = token;

      if (operation_eval.eval.had_fatal) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "fatal detectado em unary.operation\n"
        );

        // res.eval.result = false
        res.eval.had_fatal = NOX_BOOL_TRUE;
      }

      if (!token) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "token = NULL\n"
        );

        // res.eval.result = false
        res.eval.had_fatal = NOX_BOOL_TRUE;
      }

      if (res.eval.had_fatal) return res;

      res.type_inferred = NoxSemantic_get_type(node);
      res.eval.result = operation_eval.eval.result;
      return res;
    }

    // ---------------ASSIGNMENT---------------
    case NOX_AST_ASSIGNMENT: {
      NoxObject_AST_node* ident =
        node->data.assignment.identifier;
      NoxObject_AST_node* value =
        node->data.assignment.value;

      if (
        ident == NULL ||
        value == NULL ||
        ident->type != NOX_AST_IDENTIFIER ||
        ident->data.token == NULL
      ) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "assignment com LHS/RHS inválido\n"
        );

        res.eval.had_fatal = NOX_BOOL_TRUE;
        return res;
      }

      /* LHS não é "uso": não dispara undeclared.
      Resolve só pra saber se já existe e qual o tipo. */
      NoxObject_semantic_search_result search =
        NoxSemantic_scope_resolve(ident->data.token);

      if (search.had_fatal) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "fatal detectado em 'scope_resolve' no LHS\n"
        );

        res.eval.had_fatal = NOX_BOOL_TRUE;
        return res;
      }

      res.data.assignment.identifier.had_fatal =
        NOX_BOOL_FALSE;
      res.data.assignment.identifier.result =
        NOX_BOOL_TRUE;

      res.data.assignment.identifier_type =
        search.found
        ? search.symbol->declared_type
        : NOX_NONE_VALUE;

      /* Avalia o lado direito */
      NoxObject_semantic_visit_result value_eval =
        NoxSemantic_visit(value);

      res.data.assignment.value = value_eval.eval;

      if (value_eval.eval.had_fatal) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "fatal detectado em assignment.value\n"
        );

        res.eval.had_fatal = NOX_BOOL_TRUE;
        return res;
      }

      Nox_BooleanType ok = value_eval.eval.result;
      Nox_ValueType value_type = value_eval.type_inferred;

      if (value_type == NOX_NONE_VALUE ||
          value_type == NOX_INVALID_VALUE) {
        value_type = NoxSemantic_get_type(value);
      }

      /*
      Alvo é fixo se este assignment tem '| tipo |'
      ou se o símbolo existente já foi declarado
      com tipo explícito.
      */
      Nox_BooleanType target_is_fixed =
        node->data.assignment.explicit_type ||
        (search.found && search.symbol->explicit_type)
        ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

      Nox_ValueType target_type =
        node->data.assignment.explicit_type
        ? node->data.assignment.type
        : (search.found
          ? search.symbol->declared_type
          : NOX_NONE_VALUE);

      if (
        target_is_fixed &&
        value_type != NOX_INVALID_VALUE &&
        value_type != NOX_NONE_VALUE &&
        value_type != target_type
      ) {
        const NoxObject_token* err_token =
          NoxAST_get_first_token(value);

        if (err_token == NULL)
          { err_token = ident->data.token; }

        NoxObject_error_note* note = NULL;

        if (search.found &&
            search.symbol->declaration_token != NULL) {
          note = NoxError_create_note(
            "declared previously here:",
            search.symbol->declaration_token->line,
            search.symbol->declaration_token->column,
            search.symbol->declaration_token->column +
              search.symbol->declaration_token->length
          );
        }

        if (!NoxSemantic_create_error(
          NOX_ERROR, NOX_ERROR_TYPE,
          note,
          err_token->line,
          err_token->column,
          err_token->column + err_token->length,
          "cannot assign type '%s' to variable '%.*s' of type '%s'",
          NoxDebug_value_type_name_lower(value_type),
          (int)ident->data.token->length,
          ident->data.token->start,
          NoxDebug_value_type_name_lower(target_type)
        )) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "falha ao criar erro de mismatch de tipo\n"
          );
        }

        ok = NOX_BOOL_FALSE;
      }

      /* Declara/atualiza o símbolo no escopo atual */
      Nox_ValueType decl_type =
        node->data.assignment.explicit_type
        ? node->data.assignment.type
        : value_type;

      NoxObject_semantic_declaration_result decl =
        NoxSemantic_scope_declare(
          ident->data.token,
          ident->data.token,
          decl_type,
          node->data.assignment.explicit_type
        );

      if (decl.had_fatal) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "fatal detectado em 'scope_declare'\n"
        );

        res.eval.had_fatal = NOX_BOOL_TRUE;
        return res;
      }

      if (decl.status == NOX_DECL_RES_REDECLARED)
        { ok = NOX_BOOL_FALSE; }

      /*
      Variável sem tipo explícito guarda o tipo
      inferido no próprio símbolo, pra próximas
      expressões conseguirem resolver.
      */
      if (decl.symbol != NULL &&
          !decl.symbol->explicit_type &&
          value_type != NOX_INVALID_VALUE &&
          value_type != NOX_NONE_VALUE) {
        decl.symbol->declared_type = value_type;
      }

      res.type_inferred =
        node->data.assignment.explicit_type
        ? node->data.assignment.type
        : value_type;

      res.eval.result = ok;
      return res;
    }

    // -----------------BLOCK-----------------
    case NOX_AST_BLOCK: {
      // Init with false
      memset(
        &res.data.block,
        0,
        sizeof(res.data.block)
      );

      // token evaluation
      Nox_BooleanType token =
        (node->data.block.brace_token != NULL)
        ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

      res.data.block.brace_token = token;

      if (!token) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "brace_token = NULL\n"
        );
      }

      if (node->data.block.statements == NULL) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "statements = NULL\n"
        );

        res.eval.had_fatal = NOX_BOOL_TRUE;
        return res;
      }

      if (!NoxSemantic_scope_enter()) {
        res.eval.had_fatal = NOX_BOOL_TRUE;
        return res;
      }

      // statements evaluation
      size_t count =
        node->data.block.statements->count;

      Nox_BooleanType ok = NOX_BOOL_TRUE;

      for (size_t i = 0; i < count; i++) {
        /* get() devolve o endereço do slot,
        não o ponteiro guardado dentro dele. */
        NoxObject_AST_node* n =
          *(NoxObject_AST_node**)
          NoxDynaArr_get
          (node->data.block.statements, i);

        if (n == NULL) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_FATAL,
            "node %zu = NULL\n",
            i
          );

          res.data.block.statements.had_fatal =
            NOX_BOOL_TRUE;

          res.eval.had_fatal = NOX_BOOL_TRUE;

          NoxSemantic_scope_leave();
          return res;
        }

        NoxObject_semantic_visit_result visit_res =
          NoxSemantic_visit(n);

        if (visit_res.eval.had_fatal) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_FATAL,
            "propagation: visit no node %zu retornou fatal\n",
            i
          );

          res.data.block.statements.had_fatal =
            NOX_BOOL_TRUE;

          res.eval.had_fatal = NOX_BOOL_TRUE;

          NoxSemantic_scope_leave();
          return res;
        }

        if (!visit_res.eval.result) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "resultado do node %zu retornou falso\n",
            i
          );

          /* erro suave: continua, mas o bloco falhou */
          ok = NOX_BOOL_FALSE;
        }
      }

      NoxSemantic_scope_leave();

      res.data.block.statements.result = ok;
      res.eval.result = ok;
      return res;
    }

    case NOX_AST_IF: {
      // Init with false
      memset(
        &res.data.if_statement,
        0,
        sizeof(res.data.if_statement)
      );

      // If token
      if (node->data.if_statement.if_token == NULL) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "if token = NULL\n"
        );

        res.eval.had_fatal = NOX_BOOL_TRUE;
        return res;
      }

      res.data.if_statement.if_token = NOX_BOOL_TRUE;

      // if condition
      if (node->data.if_statement.condition == NULL) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "condition = NULL\n"
        );

        res.data.if_statement.condition.had_fatal =
          NOX_BOOL_TRUE;

        res.eval.had_fatal = NOX_BOOL_TRUE;
        return res;
      }

      NoxObject_semantic_visit_result cond_res =
        NoxSemantic_visit(node->data.if_statement.condition);

      res.data.if_statement.condition = cond_res.eval;

      if (cond_res.eval.had_fatal) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "propagation: fatal retornado na avaliação da condição\n"
        );

        res.eval.had_fatal = NOX_BOOL_TRUE;
        return res;
      }

      Nox_BooleanType ok = cond_res.eval.result;

      if (!cond_res.eval.result) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "resultado da avaliação da condição retornou falso\n"
        );
      }

      // then branch
      if (node->data.if_statement.then_branch == NULL) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "then branch = NULL\n"
        );

        res.data.if_statement.then_branch.had_fatal =
          NOX_BOOL_TRUE;

        res.eval.had_fatal = NOX_BOOL_TRUE;
        return res;
      }

      /* Um único escopo pros dois ramos (igual ao executor) */
      if (!NoxSemantic_scope_enter()) {
        res.eval.had_fatal = NOX_BOOL_TRUE;
        return res;
      }

      size_t then_count =
        node->data.if_statement.then_branch->count;

      Nox_BooleanType then_ok = NOX_BOOL_TRUE;

      for (size_t i = 0; i < then_count; i++) {
        NoxObject_AST_node* n =
          *(NoxObject_AST_node**)
          NoxDynaArr_get
          (node->data.if_statement.then_branch, i);

        if (n == NULL) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_FATAL,
            "then: node %zu = NULL\n",
            i
          );

          res.data.if_statement.then_branch.had_fatal =
            NOX_BOOL_TRUE;

          res.eval.had_fatal = NOX_BOOL_TRUE;

          NoxSemantic_scope_leave();
          return res;
        }

        NoxObject_semantic_visit_result visit_res =
          NoxSemantic_visit(n);

        if (visit_res.eval.had_fatal) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_FATAL,
            "propagation: then: visit no node %zu retornou fatal\n",
            i
          );

          res.data.if_statement.then_branch.had_fatal =
            NOX_BOOL_TRUE;

          res.eval.had_fatal = NOX_BOOL_TRUE;

          NoxSemantic_scope_leave();
          return res;
        }

        if (!visit_res.eval.result) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "then: resultado do node %zu retornou falso\n",
            i
          );

          then_ok = NOX_BOOL_FALSE;
        }
      }

      res.data.if_statement.then_branch.result = then_ok;
      ok = (ok && then_ok) ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

      if (node->data.if_statement.else_token == NULL) {
        /* else doesn't exists */ 
        NoxSemantic_scope_leave();

        res.eval.result = ok;
        return res; 
      }

      res.data.if_statement.else_token = NOX_BOOL_TRUE;

      if (node->data.if_statement.else_branch == NULL) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "else_token existe mas else_branch = NULL\n"
        );

        res.data.if_statement.else_branch.had_fatal =
          NOX_BOOL_TRUE;

        res.eval.had_fatal = NOX_BOOL_TRUE;

        NoxSemantic_scope_leave();
        return res;
      }

      size_t else_count =
        node->data.if_statement.else_branch->count;

      Nox_BooleanType else_ok = NOX_BOOL_TRUE;

      for (size_t i = 0; i < else_count; i++) {
        NoxObject_AST_node* n =
          *(NoxObject_AST_node**)
          NoxDynaArr_get
          (node->data.if_statement.else_branch, i);

        if (n == NULL) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_FATAL,
            "else: node %zu = NULL\n",
            i
          );

          res.data.if_statement.else_branch.had_fatal =
            NOX_BOOL_TRUE;

          res.eval.had_fatal = NOX_BOOL_TRUE;

          NoxSemantic_scope_leave();
          return res;
        }

        NoxObject_semantic_visit_result visit_res =
          NoxSemantic_visit(n);

        if (visit_res.eval.had_fatal) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_FATAL,
            "propagation: else: visit no node %zu retornou fatal\n",
            i
          );

          res.data.if_statement.else_branch.had_fatal =
            NOX_BOOL_TRUE;

          res.eval.had_fatal = NOX_BOOL_TRUE;

          NoxSemantic_scope_leave();
          return res;
        }

        if (!visit_res.eval.result) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "else: resultado do node %zu retornou falso\n",
            i
          );

          else_ok = NOX_BOOL_FALSE;
        }
      }

      res.data.if_statement.else_branch.result = else_ok;
      ok = (ok && else_ok) ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

      NoxSemantic_scope_leave();

      res.eval.result = ok;
      return res;
    }
    case NOX_AST_WHILE: {
      // Init with false
      memset(
        &res.data.while_statement,
        0,
        sizeof(res.data.while_statement)
      );

      // token
      if (node->data.while_statement.while_token == NULL)
      {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "while token = NULL\n"
        );

        res.eval.had_fatal = NOX_BOOL_TRUE;
        return res;
      }

      res.data.while_statement.while_token =
        NOX_BOOL_TRUE;

      // condition
      if (node->data.while_statement.condition == NULL) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "condition = NULL\n"
        );

        res.data.while_statement.condition.had_fatal =
          NOX_BOOL_TRUE;

        res.eval.had_fatal = NOX_BOOL_TRUE;
        return res;
      }

      NoxObject_semantic_visit_result cond_res =
        NoxSemantic_visit(node->data.while_statement.condition);

      res.data.while_statement.condition = cond_res.eval;

      if (cond_res.eval.had_fatal) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "propagation: fatal retornado na avaliação da condição\n"
        );

        res.eval.had_fatal = NOX_BOOL_TRUE;
        return res;
      }

      Nox_BooleanType ok = cond_res.eval.result;

      if (!cond_res.eval.result) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "resultado da avaliação da condição retornou falso\n"
        );
      }

      // body
      if (node->data.while_statement.body == NULL) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "body = NULL\n"
        );

        res.data.while_statement.body.had_fatal =
          NOX_BOOL_TRUE;

        res.eval.had_fatal = NOX_BOOL_TRUE;
        return res;
      }

      if (!NoxSemantic_scope_enter()) {
        res.eval.had_fatal = NOX_BOOL_TRUE;
        return res;
      }

      /* Dentro do laço, break/continue passam a ser válidos */
      if (NOX_SEMANTIC_CTX != NULL)
        { NOX_SEMANTIC_CTX->loop_depth++; }

      size_t count =
        node->data.while_statement.body->count;

      Nox_BooleanType body_ok = NOX_BOOL_TRUE;

      for (size_t i = 0; i < count; i++) {
        NoxObject_AST_node* n =
          *(NoxObject_AST_node**)
          NoxDynaArr_get
          (node->data.while_statement.body, i);

        if (n == NULL) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_FATAL,
            "body: node %zu = NULL\n",
            i
          );

          res.data.while_statement.body.had_fatal =
            NOX_BOOL_TRUE;

          res.eval.had_fatal = NOX_BOOL_TRUE;

          if (NOX_SEMANTIC_CTX != NULL)
            { NOX_SEMANTIC_CTX->loop_depth--; }

          NoxSemantic_scope_leave();
          return res;
        }

        NoxObject_semantic_visit_result visit_res =
          NoxSemantic_visit(n);

        if (visit_res.eval.had_fatal) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_FATAL,
            "propagation: body: visit no node %zu retornou fatal\n",
            i
          );

          res.data.while_statement.body.had_fatal =
            NOX_BOOL_TRUE;

          res.eval.had_fatal = NOX_BOOL_TRUE;

          if (NOX_SEMANTIC_CTX != NULL)
            { NOX_SEMANTIC_CTX->loop_depth--; }

          NoxSemantic_scope_leave();
          return res;
        }

        if (!visit_res.eval.result) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "body: resultado do node %zu retornou falso\n",
            i
          );

          body_ok = NOX_BOOL_FALSE;
        }
      }

      if (NOX_SEMANTIC_CTX != NULL)
        { NOX_SEMANTIC_CTX->loop_depth--; }

      NoxSemantic_scope_leave();

      res.data.while_statement.body.result = body_ok;
      ok = (ok && body_ok) ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

      res.eval.result = ok;
      return res;
    }
  }

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_FATAL,
    "tipo da AST (%s) não suportado\n",
    NoxDebug_show_ast_type(node)
  );
  res.eval.had_fatal = NOX_BOOL_TRUE;
  return res;
}

/*=======================================*/


/* =====================
Pipeline do analisador
===================== */
static inline NoxObject_semantic_result
  NoxSemantic_analyze_all
  (const NoxObject_AST_program* program) {
  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "inicializado\n"
  );

  NoxObject_semantic_result r;
  r.result = NOX_BOOL_FALSE;
  r.had_fatal = NOX_BOOL_TRUE;

  if (program == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "program NULL\n"
    );
    return r;
  }

  if (program->statements == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "program->statements = NULL\n"
    );
    return r;
  }

  /* Programa vazio é válido: nada pra checar. */
  r.had_fatal = NOX_BOOL_FALSE;
  r.result = NOX_BOOL_TRUE;

  Nox_BooleanType ok = NOX_BOOL_TRUE;

  for (
    size_t i = 0;
    i < program->statements->count;
    i++
  ) {
    NoxObject_AST_node* node =
      *(NoxObject_AST_node**)
      NoxDynaArr_get(program->statements, i);

    if (node == NULL) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "statement %zu = NULL\n",
        i
      );

      r.had_fatal = NOX_BOOL_TRUE;
      r.result = NOX_BOOL_FALSE;
      return r;
    }

    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_VERIFY,
      "========== STATEMENT %zu (%s) ==========\n",
      i,
      NoxDebug_show_ast_type(node)
    );

    NoxObject_semantic_visit_result visit_res =
      NoxSemantic_visit(node);

    /* Árvore de debug do resultado (só com -debug=all/draw) */
    NoxDebug_show_visit_result(visit_res);

    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_VERIFY,
      "=========================================\n"
    );

    if (visit_res.eval.had_fatal) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "statement %zu retornou fatal\n",
        i
      );

      r.had_fatal = NOX_BOOL_TRUE;
      r.result = NOX_BOOL_FALSE;
      return r;
    }

    if (!visit_res.eval.result)
      { ok = NOX_BOOL_FALSE; }
  }

  if (NOX_SEMANTIC_CTX != NULL &&
      NOX_SEMANTIC_CTX->had_fatal) {
    r.had_fatal = NOX_BOOL_TRUE;
    r.result = NOX_BOOL_FALSE;
    return r;
  }

  r.result = ok;
  return r;
}

/* Mantido como atalho do teste antigo:
<variavel> = <nó binário> */
static inline NoxObject_semantic_result
  NoxSemantic_analyze
  (const NoxObject_AST_program* program) {
  return NoxSemantic_analyze_all(program);
}
/* =================================== */