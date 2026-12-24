#pragma once

#include "../aux_files/debug.h"
#include "../aux_files/dynamic_array.h"
#include "../aux_files/globals.h"

#include "../error/error_structures.h"

#include "../structures/ast_structures.h"
#include "../structures/structures.h"
#include "../structures/semantic_structures.h"

#include "../semantic_analyzer/semantic_analyzer_aux.h"
#include "../semantic_analyzer/semantic_analyzer_control.h"
#include "../semantic_analyzer/semantic_analyzer_eval.h"

#include "../var/var.h"

#include <stddef.h>
#include <stdlib.h>

/* Global context for all the analyzer */
NoxObject_semantic_context* NOX_SEMANTIC_CTX = NULL;

/*=======================================
=========== AUXILIAR FUNCTIONS ==========
=======================================*/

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
/*=====================================*/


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

/* -------- Identifier Analysis -------- */
static inline NoxObject_semantic_visit_result
  NoxSemantic_analyze_identifier
  (const NoxObject_AST_node* node) {
  
  NoxObject_semantic_visit_result res;
  memset(
    &res.eval,
    0,
    sizeof(res.eval)
  );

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

  res.type = node->type;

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
      "cannot use typename \"%.*s\" in conditional expression",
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
      "use of undeclared identifier \"%.*s\"",
      (int)t->length, t->start
    )) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "falha ao criar erro 'use of undeclared identifier'\n"
      );
    }

    res.type_inferred = NOX_INVALID_VALUE;
    return res;
  }

  /* use of undefined identifier */
  if (!search.symbol->is_initialized) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_TRACE,
      "use of undeclared identifier"
    );

    if (search.symbol->name_token != NULL) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        " \"%.*s\"",
        (int)search.symbol->name_token->length,
        search.symbol->name_token->start
      );
    }

    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_TRACE,
      "\n"
    );

    NoxObject_error_note* note = NULL;

    if (search.symbol->declaration_token != NULL) {
      note = NoxError_create_note(
        "declared here:",
        search.symbol->declaration_token->line,
        search.symbol->declaration_token->column,
        0
      );

      if (note == NULL) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "failure while creating 'declared here' note\n"
        );
      }
    }

    if (!NoxSemantic_create_error(
      NOX_ERROR, NOX_ERROR_SEMANTIC,
      note,
      t->line, t->column, t->column + t->length,
      "use of undefined identifier \"%.*s\"",
      (int)t->length, t->start
    )) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "failure while creating 'use of undefined identifier' error\n"
      );
    }

    res.type_inferred = NOX_INVALID_VALUE;
    return res;
  }

  res.type_inferred = search.symbol->declared_type;
  res.eval.result = NOX_BOOL_TRUE;
  return res;
}
/* ------------------------------------- */


/* ---------- Literal Analysis ---------- */
static inline NoxObject_semantic_visit_result
  NoxSemantic_analyze_literal
  (const NoxObject_AST_node* node) {
  NoxObject_semantic_visit_result eval;
  memset(
    &eval.eval,
    0,
    sizeof(eval.eval)
  );

  eval.eval.had_fatal = NOX_BOOL_TRUE;
  eval.type = NOX_AST_LITERAL;
  eval.type_inferred = NOX_INVALID_VALUE;

  eval.data.token = NOX_BOOL_FALSE;

  if (!NoxSemantic_self_evaluation(__func__, NOX_BOOL_FALSE))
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

  if (node->type != NOX_AST_LITERAL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node->type != NOX_AST_LITERAL\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    // fatal = true
    // result = false
    return eval;
  }

  if (node->data.token == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "token = NULL\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    // fatal = true
    // result = false
    return eval;
  }

  // Parser can create placeholders for declaration (decl)
  if (node->data.token->literal_type != NOX_VALUE_NONE &&
      node->data.token->start == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "token->start = NULL\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    // fatal = true
    // result = false
    return eval;
  }

  eval.type_inferred = NoxSemantic_get_type(node);

  eval.data.token = NOX_BOOL_TRUE;

  eval.eval.had_fatal = NOX_BOOL_FALSE;
  eval.eval.result = NOX_BOOL_TRUE;

  return eval;
}
/* -------------------------------------- */


/* ----------- Unary Analysis ----------- */
static inline NoxObject_semantic_visit_result
  NoxSemantic_analyze_unary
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
  eval.type = NOX_AST_UNARY;
  eval.type_inferred = NOX_INVALID_VALUE;

  memset(
    &eval.data.unary,
    0,
    sizeof(eval.data.unary)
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

  if (node->type != NOX_AST_UNARY) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node->type != NOX_AST_UNARY\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    // fatal = true
    // result = false
    return eval;
  }
  
  Nox_BooleanType token =
    node->data.unary.token != NULL
    ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "token: %s\n",
    token ? "true" : "false"
  );

  // operation evaluation
  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "evaluating operation\n"
  );

  NoxObject_semantic_visit_result operation_eval =
    NoxSemantic_visit(node->data.unary.operation);

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "operation evaluation: res=%s | fatal=%s\n",
    operation_eval.eval.result ? "true" : "false",
    operation_eval.eval.had_fatal ? "true" : "false"
  );

  eval.data.unary.operation = operation_eval.eval;
  eval.data.unary.token = token;

  if (operation_eval.eval.had_fatal) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "fatal detectado em unary.operation\n"
    );

    // eval.eval.result = false
    eval.eval.had_fatal = NOX_BOOL_TRUE;
  }

  if (!token) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "token = NULL\n"
    );

    // eval.eval.result = false
    eval.eval.had_fatal = NOX_BOOL_TRUE;
  }

  switch (node->data.unary.operand) {
    case NOX_AST_NOT: {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_INFO,
        "operand type: %s | operand type inferred: %s\n",
        NoxDebug_show_ast_type(node->data.unary.operation),
        NoxDebug_value_type_name_lower(operation_eval.type_inferred)
      );

      if (operation_eval.type == NOX_AST_LITERAL &&
          operation_eval.type_inferred != NOX_BOOL_VALUE) {
        if (!NoxSemantic_create_error(
          NOX_ERROR, NOX_ERROR_TYPE,
          NULL,
          node->data.unary.operation->data.token->line,
          node->data.unary.operation->data.token->column,
          node->data.unary.operation->data.token->column +
            node->data.unary.operation->data.token->length,
          "operator \"not\" requires a boolean operand, got %s",
          NoxDebug_literal_type_name_lower(
            node->data.unary.operation->data.token->literal_type
          )
        )) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "failure while creating type mismatch error\n"
          );

          eval.eval.had_fatal = NOX_BOOL_TRUE;
        }

        return eval;
      }

      if (operation_eval.type == NOX_AST_IDENTIFIER) {
        NoxObject_semantic_search_result res =
          NoxSemantic_scope_resolve(
            node->data.unary.operation->data.token
          );

        if (res.had_fatal) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "propagation: operation token resolve returned false\n"
          );
  
          eval.eval.had_fatal = NOX_BOOL_TRUE;
          return eval;
        };

        if (!res.found) {
          if (!NoxSemantic_create_error(
            NOX_ERROR, NOX_ERROR_TYPE,
            NULL,
            node->data.unary.operation->data.token->line,
            node->data.unary.operation->data.token->column,
            node->data.unary.operation->data.token->column +
              node->data.unary.operation->data.token->length,
            "use of undeclared identifier \"%.*s\"",
            (int)node->data.unary.operation->data.token->length,
            node->data.unary.operation->data.token->start
          )) {
            NOX_SEMANTIC_DEBUG_LOG(
              NOX_DEBUG_ERROR,
              "failure while creating undeclared identifier error\n"
            );

            eval.eval.had_fatal = NOX_BOOL_TRUE;
          }

          return eval;
        }

        if (res.symbol->declared_type != NOX_BOOL_VALUE) {
          NoxObject_error_note* note = NULL;

          if (res.symbol->declaration_token != NULL) {
            note = NoxError_create_note(
              "last assignment here:",
              res.symbol->declaration_token->line,
              res.symbol->declaration_token->column,
              0
            );

            if (note == NULL) {
              NOX_SEMANTIC_DEBUG_LOG(
                NOX_DEBUG_ERROR,
                "failure while creating error note 'last assignment here'\n"
              );
            }
          }

          if (!NoxSemantic_create_error(
            NOX_ERROR, NOX_ERROR_TYPE,
            note,
            node->data.unary.operation->data.token->line,
            node->data.unary.operation->data.token->column,
            node->data.unary.operation->data.token->column +
              node->data.unary.operation->data.token->length,
            "operator \"not\" requires a boolean operand, got %s",
            NoxDebug_value_type_name_lower(
              res.symbol->declared_type
            )
          )) {
            NOX_SEMANTIC_DEBUG_LOG(
              NOX_DEBUG_ERROR,
              "failure while creating type mismatch error\n"
            );

            eval.eval.had_fatal = NOX_BOOL_TRUE;
          }

          return eval;
        }
      }
    } break;

    default: {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "operand %s not recognised in unary\n",
        NoxDebug_show_ast_operator(node->data.unary.operand)
      );

      eval.eval.had_fatal = NOX_BOOL_TRUE;
    } break;
  }
  if (eval.eval.had_fatal) return eval;

  eval.type_inferred = NoxSemantic_get_type(node);
  eval.eval.result = operation_eval.eval.result;

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "type_inferred: %s\n",
    NoxDebug_value_type_name(eval.type_inferred)
  );

  return eval;
}
/* -------------------------------------- */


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
  eval.type = NOX_AST_BINARY;
  eval.type_inferred = NOX_INVALID_VALUE;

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

  // Desvio lógico para AND e OR
  // já ocorre aqui, nos visits
  const NoxObject_semantic_visit_result left_res =
    NoxSemantic_visit(node->data.binary.left);
  const NoxObject_semantic_visit_result right_res =
    NoxSemantic_visit(node->data.binary.right);

  if (left_res.eval.had_fatal || right_res.eval.had_fatal) {
    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    // fatal = true

    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: '%s' visit retornou fatal\n",
      left_res.eval.had_fatal && right_res.eval.had_fatal 
      ? "right' e 'left"
      : left_res.eval.had_fatal 
        ? "left" : "right"
    );

    return eval;
  }

  if (!left_res.eval.result || !right_res.eval.result) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "visit de %s retornaram result false\n",
      !left_res.eval.result && !right_res.eval.result
      ? "left e right"
      : !left_res.eval.result
        ? "left" : "right"
    );

    // result = false
    eval.eval.had_fatal = NOX_BOOL_FALSE;
    return eval;
  }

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
      // binary.left.result = false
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

  eval.data.binary.left = left_res.eval;
  eval.data.binary.right = right_res.eval;

  const Nox_ASTOperator op = 
    node->data.binary.op;

  if (op == NOX_AST_EQUAL ||
      op == NOX_AST_NOT_EQUAL ||
      op == NOX_AST_LESS ||
      op == NOX_AST_LESS_EQUAL ||
      op == NOX_AST_GREATER ||
      op == NOX_AST_GREATER_EQUAL)
  { eval.type_inferred = NOX_BOOL_VALUE; }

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
    eval.type_inferred = NOX_BOOL_VALUE;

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
        "self-comparison always evaluates to %s; did you mean \"%s\"?",
        node->data.binary.op == NOX_AST_EQUAL
        ? "true" : "false",
        node->data.binary.op == NOX_AST_EQUAL
        ? "true" : "false"
      )) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "falha ao criar aviso 'self-comparison always evaluates to %s'\n",
          node->data.binary.op == NOX_AST_EQUAL
          ? "true"
          : "false"
        );

        NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;

        // result = false
        eval.eval.had_fatal = NOX_BOOL_TRUE;
        return eval;
      }

      eval.eval.result = NOX_BOOL_TRUE;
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
        "comparison between literal string (\"%.*s\") and null always evaluates to false",
        (int)t->length, t->start
      )) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "falha ao criar aviso 'comparison between literal string (...) and null always evaluates to false'\n"
        );

        NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;

        // result = false
        eval.eval.had_fatal = NOX_BOOL_TRUE;

        return eval;
      }

      eval.eval.result = NOX_BOOL_TRUE;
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

      if (node->data.binary.op_token == NULL)
        { return eval; }

      NOX_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "","",
        " | start=%s | line=%zu | c_st=%zu | len=%zu",
        node->data.binary.op_token->start == NULL ? "NULL" : "ok",
        node->data.binary.op_token->line,
        node->data.binary.op_token->column,
        node->data.binary.op_token->length
      );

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
            "operator \"%s\" cannot be used to compare strings",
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

    eval.type_inferred = NOX_BOOL_VALUE;

    if (
      (is_left_value_null && is_right_value_null) &&
      (node->data.binary.op == NOX_AST_EQUAL ||
       node->data.binary.op == NOX_AST_NOT_EQUAL)
      ) {
      if (!NoxSemantic_create_error(
        NOX_WARNING, NOX_ERROR_WARNING,
        NULL,
        left_token->line,
        left_token->column, 
        right_token->column + right_token->length,
        "self-comparison always evaluates to %s",
        node->data.binary.op == NOX_AST_EQUAL
        ? "true"
        : "false"
      )) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "falha ao criar aviso 'self-comparison always evaluates to %s'\n",
          node->data.binary.op == NOX_AST_EQUAL
          ? "true"
          : "false"
        );

        NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;

        eval.eval.had_fatal = NOX_BOOL_TRUE;
      }
    }
    else if (is_left_value_null && is_right_value_null) {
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

      if (node->data.binary.op_token == NULL)
        { return eval; }

      NOX_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "","",
        " | start=%s | line=%zu | c_st=%zu | len=%zu",
        node->data.binary.op_token->start == NULL ? "NULL" : "ok",
        node->data.binary.op_token->line,
        node->data.binary.op_token->column,
        node->data.binary.op_token->length
      );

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
            "cannot compare null with operator \"%s\"",
            op_strs[i]
          )) {
            NOX_SEMANTIC_DEBUG_LOG(
              NOX_DEBUG_FATAL,
              "falha ao criar erro \"cannot compare null with operator \"%s\"\"\n",
              op_strs[i]
            );

            NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;

            // result = false
            eval.eval.had_fatal = NOX_BOOL_TRUE;
            return eval;
          }
        }
      }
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
            "use of undeclared identifier \"%.*s\"",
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
        "comparison between %s and null always evaluates to false",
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

        return eval;
      }
    }

    eval.eval.result = NOX_BOOL_TRUE;
    return eval;
  }

  eval.eval.result = NOX_BOOL_TRUE;
  eval.data.binary.left.result = NOX_BOOL_TRUE;
  eval.data.binary.right.result = NOX_BOOL_TRUE;
  eval.data.binary.op = NOX_BOOL_TRUE;
  return eval;
}
/* ------------------------------------- */


/* -------- Assignment Analysis -------- */
static inline NoxObject_semantic_visit_result
  NoxSemantic_analyze_assignment
  (const NoxObject_AST_node* node) {
  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "started\n"
  );

  NoxObject_semantic_visit_result res;

  memset(
    &res,
    0,
    sizeof(res)
  );

  res.type = NOX_AST_ASSIGNMENT;

  memset(
    &res.data.assignment,
    0,
    sizeof(res.data.assignment)
  );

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
      "assignment with invalid LHS/RHS\n"
    );

    res.eval.had_fatal = NOX_BOOL_TRUE;
    return res;
  }

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "RHS type: %s | LHS type: %s\n",
    NoxDebug_show_ast_type(ident),
    NoxDebug_show_ast_type(value)
  );

  /* LHS não é "uso": não dispara undeclared.
  Resolve só pra saber se já existe e qual o tipo. */
  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "resolving identifier\n"
  );
  NoxObject_semantic_search_result search =
    NoxSemantic_scope_resolve(ident->data.token);

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "found=%s | fatal=%s",
    search.found ? "true" : "false",
    search.had_fatal ? "true" : "false"
  );

  if (search.found) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_INFO,
      "", "",
      " | is_const=%s | identifier=%.*s | decl_t=%s | expl_t=%s",
      search.symbol->is_constant ? "true" : "false",
      (int)search.symbol->name_token->length,
      search.symbol->name_token->start,
      NoxDebug_value_type_name_lower(search.symbol->declared_type),
      search.symbol->explicit_type ? "true" : "false"
    );
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "", "","\n"
  );

  if (search.had_fatal) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "detected fatal in 'scope_resolve' at LHS\n"
    );

    res.eval.had_fatal = NOX_BOOL_TRUE;
    return res;
  }


  // Try to modify constant
  if (
      search.found && 
      search.symbol->is_constant &&
      search.symbol->is_initialized
    ) {
    NoxObject_error_note* note = NULL;

    if (search.found &&
        search.symbol->declaration_token != NULL) {
      note = NoxError_create_note(
        "previously defined here:",
        search.symbol->declaration_token->line,
        1, 0
      );
    }

    if (!NoxSemantic_create_error(
      NOX_ERROR, NOX_ERROR_SEMANTIC,
      note,
      ident->data.token->line,
      1, 0,
      "constant \"%.*s\" is not reassignable",
      ident->data.token->length,
      ident->data.token->start
    )) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "failure while creating constant reassign error\n"
      );
    }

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

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "value evaluation: result=%s | fatal=%s | type=%s\n",
    value_eval.eval.result ? "true" : "false",
    value_eval.eval.had_fatal ? "true" : "false",
    NoxDebug_ast_type_name(value_eval.type)
  );

  res.data.assignment.value = value_eval.eval;

  if (value_eval.eval.had_fatal) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "detected fatal in assignment.value\n"
    );

    res.eval.had_fatal = NOX_BOOL_TRUE;
    return res;
  }

  Nox_BooleanType ok = value_eval.eval.result;
  Nox_ValueType value_type = value_eval.type_inferred;

  if (value_type == NOX_NONE_VALUE ||
      value_type == NOX_INVALID_VALUE) {
    value_type = NoxSemantic_get_type(value);

    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_INFO,
      "value_type: %s -> %s (fallback)\n",
      NoxDebug_value_type_name(value_eval.type_inferred),
      NoxDebug_value_type_name(value_type)
    );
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

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "target_is_fixed=%s | target_type=%s\n",
    target_is_fixed ? "true" : "false",
    NoxDebug_value_type_name_lower(target_type)
  );

  if (target_is_fixed) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_INFO,
      "type check: %s -> %s | compatible=%s\n",
      NoxDebug_value_type_name(value_type),
      NoxDebug_value_type_name(target_type),
      value_type != NOX_INVALID_VALUE &&
      value_type != NOX_NONE_VALUE &&
      value_type != target_type
      ? "false" : "true"
    );
  }

  if (
    target_is_fixed &&
    value_type != NOX_INVALID_VALUE &&
    value_type != NOX_NONE_VALUE &&
    value_type != NOX_NULL_VALUE &&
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
      0,
      "cannot assign type %s to variable \"%.*s\" of type %s",
      NoxDebug_value_type_name_lower(value_type),
      (int)ident->data.token->length,
      ident->data.token->start,
      NoxDebug_value_type_name_lower(target_type)
    )) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "failure while creating type mismatch error\n"
      );
    }

    ok = NOX_BOOL_FALSE;
  }

  /* Declara/atualiza o símbolo no escopo atual */
  Nox_ValueType decl_type =
    node->data.assignment.explicit_type
    ? node->data.assignment.type
    : value_type;

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "declaring identifier \"%.*s\" | decl_type=%s\n",
    (int)ident->data.token->length,
    ident->data.token->start,
    NoxDebug_value_type_name_lower(decl_type)
  );

  NoxObject_semantic_declaration_result decl =
    NoxSemantic_scope_declare(
      ident->data.token,
      ident->data.token,
      decl_type,
      node->data.assignment.explicit_type
    );

  decl.symbol->is_constant = node->data.assignment.is_constant;

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "decl res: fatal=%s | status=%s | symbol=%s\n",
    decl.had_fatal ? "true" : "false",
    NoxDebug_show_declaration_result(decl.status),
    decl.symbol != NULL ? "OK" : "NULL"
  );

  if (decl.had_fatal) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "detected fatal in 'scope_declare'\n"
    );

    res.eval.had_fatal = NOX_BOOL_TRUE;
    return res;
  }

  if (decl.status == NOX_DECL_RES_REDECLARED)
    { ok = NOX_BOOL_FALSE; }

  if (decl.symbol != NULL) {
    decl.symbol->is_initialized =
      (
        ok &&
        value_type != NOX_NONE_VALUE &&
        value_type != NOX_INVALID_VALUE
      )
      ? NOX_BOOL_TRUE
      : NOX_BOOL_FALSE;
  }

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

  res.type_inferred = value_type;
  res.eval.result = ok;
  return res;
}
/* ------------------------------------- */


/* ----------- Block Analysis ----------- */
static inline NoxObject_semantic_visit_result
  NoxSemantic_analyze_block
  (const NoxObject_AST_node* node) {
  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "iniciado\n"
  );

  NoxObject_semantic_visit_result res;
  memset(
    &res.eval,
    0,
    sizeof(res.eval)
  );

  memset(
    &res.data.block,
    0,
    sizeof(res.data.block)
  );

  res.eval.had_fatal = NOX_BOOL_TRUE;
  res.type = NOX_AST_BLOCK;
  res.type_inferred = NOX_INVALID_VALUE;

  if (!NoxSemantic_self_evaluation(__func__, NOX_BOOL_TRUE))
  { return res; }

  if (node == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node = NULL\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    // fatal = true
    // result = false
    return res;
  }

  if (node->type != NOX_AST_BLOCK) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node->type != NOX_AST_BLOCK\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    // fatal = true
    // result = false
    return res;
  }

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
/* -------------------------------------- */


/* ------------ If Analysis ------------ */
static inline NoxObject_semantic_visit_result
  NoxSemantic_analyze_if_statement
  (const NoxObject_AST_node* node) {
  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "iniciado\n"
  );

  NoxObject_semantic_visit_result res;
  memset(
    &res.eval,
    0,
    sizeof(res.eval)
  );

  memset(
    &res.data.if_statement,
    0,
    sizeof(res.data.if_statement)
  );

  res.eval.had_fatal = NOX_BOOL_TRUE;
  res.type = NOX_AST_IF;
  res.type_inferred = NOX_INVALID_VALUE;

  if (!NoxSemantic_self_evaluation(__func__, NOX_BOOL_TRUE))
  { return res; }

  if (node == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node = NULL\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    // fatal = true
    // result = false
    return res;
  }

  if (node->type != NOX_AST_IF) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node->type != NOX_AST_IF\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    // fatal = true
    // result = false
    return res;
  }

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

  res.eval.had_fatal = NOX_BOOL_FALSE;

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
/* ------------------------------------- */


/* ----------- While Analysis ----------- */
static inline NoxObject_semantic_visit_result
  NoxSemantic_analyze_while_statement
  (const NoxObject_AST_node* node) {
  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "iniciado\n"
  );

  NoxObject_semantic_visit_result res;
  memset(
    &res.eval,
    0,
    sizeof(res.eval)
  );

  memset(
    &res.data.while_statement,
    0,
    sizeof(res.data.while_statement)
  );

  res.eval.had_fatal = NOX_BOOL_TRUE;
  res.type = NOX_AST_WHILE;
  res.type_inferred = NOX_INVALID_VALUE;

  if (!NoxSemantic_self_evaluation(__func__, NOX_BOOL_TRUE))
  { return res; }

  if (node == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node = NULL\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    // fatal = true
    // result = false
    return res;
  }

  if (node->type != NOX_AST_WHILE) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node->type != NOX_AST_WHILE\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    // fatal = true
    // result = false
    return res;
  }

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

  res.eval.had_fatal = NOX_BOOL_FALSE;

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
/* -------------------------------------- */

/*=========================================
========= AUXILIAR VISIT FUNCTION =========
=========================================*/

/*------------------------------------------------------
~~ brief ~~

Visit function is responsible for recursively analyzing
each AST node and performing semantic validation.
------------------------------------------------------*/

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
    // ----------------BREAK / CONTINUE----------------
    case NOX_AST_CONTINUE: // fall-through
    case NOX_AST_BREAK: {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "analisando %s\n",
        node->type == NOX_AST_CONTINUE
        ? "CONTINUE" : "BREAK"
      );

      if (node->data.token == NULL ||
          node->data.token->start == NULL) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "%s = NULL\n",
          node->data.token == NULL
          ? "token" : "token->start"
        );

        res.eval.had_fatal = NOX_BOOL_TRUE;
        return res;
      }

      res.data.token = NOX_BOOL_TRUE;
      res.eval.result = NOX_BOOL_TRUE;
      return res;
    }

    // ------------------LITERAL-----------------
    case NOX_AST_LITERAL: { 
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "iniciando analyze_literal\n"
      );
      return NoxSemantic_analyze_literal(node);
    }

    // ----------------IDENTIFIER----------------
    case NOX_AST_IDENTIFIER: { 
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "iniciando analyze_identifier\n"
      );
      return NoxSemantic_analyze_identifier(node);
    }

    // -----------------BINARY-----------------
    case NOX_AST_BINARY: {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "iniciando analyze_binary\n"
      );
      return NoxSemantic_analyze_binary(node);
    }

    // -----------------UNARY-----------------
    case NOX_AST_UNARY: {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "iniciando analyze_unary\n"
      );
      return NoxSemantic_analyze_unary(node);
    }

    // ---------------ASSIGNMENT---------------
    case NOX_AST_ASSIGNMENT: {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "iniciando analyze_assignment\n"
      );
      return NoxSemantic_analyze_assignment(node);
    }

    // -----------------BLOCK-----------------
    case NOX_AST_BLOCK: {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "iniciando analyze_block\n"
      );
      return NoxSemantic_analyze_block(node);
    }

    // -------------------IF-------------------
    case NOX_AST_IF: {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "iniciando analyze_if_statement\n"
      );
      return NoxSemantic_analyze_if_statement(node);
    }

    // -----------------WHILE-----------------
    case NOX_AST_WHILE: {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "iniciando analyze_while_statement\n"
      );
      return NoxSemantic_analyze_while_statement(node);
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