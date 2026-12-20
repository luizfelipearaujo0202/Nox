#pragma once

#include "../error/error_structures.h"

#include "../structures/ast_structures.h"
#include "../structures/semantic_structures.h"
#include "../structures/structures.h"

#include "semantic_analyzer_aux.h"

#include "../aux_files/debug.h"
#include "../aux_files/globals.h"

/*==========================================
=========== EVALUATION FUNCTIONS ===========
==========================================*/

// Forward declarations ---------------
static inline NoxObject_semantic_visit_result
  NoxSemantic_analyze_binary
  (const NoxObject_AST_node* node);
// ------------------------------------

/* Operand evaluation */
static inline NoxObject_semantic_result
  NoxSemantic_evaluate_operand
  (const NoxObject_AST_node* node) {

  NoxObject_semantic_result eval;
  eval.had_fatal = NOX_BOOL_TRUE;
  eval.result = NOX_BOOL_FALSE;

  if (!NoxSemantic_self_evaluation(__func__, NOX_BOOL_FALSE))
  { return eval; }

  if (node == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node = NULL\n"
    );

    return eval;
  }
  
  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "========== NODE (needs 'draw' flag) ==========\n"
  );

  NoxDebug_show_ast(node);

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "==============================================\n"
  );


  if (node->type == NOX_AST_BINARY)
    { return NoxSemantic_analyze_binary(node).eval; }

  eval.had_fatal = NOX_BOOL_FALSE;

  if (node->type == NOX_AST_LITERAL) {
    // fatal = false
    eval.result = NOX_BOOL_TRUE;

    if (
      node->data.token->literal_type != NOX_VALUE_TRUE &&
      node->data.token->literal_type != NOX_VALUE_FALSE &&
      node->data.token->literal_type != NOX_VALUE_INT_LITERAL &&
      node->data.token->literal_type != NOX_VALUE_FLOAT_LITERAL
    ) {
      const NoxObject_token* t =
        node->data.token;

      NoxSemantic_create_error(
        NOX_ERROR,
        NOX_ERROR_TYPE, 
        NULL,
        t->line, t->column, 
        t->column + t->length,
        "%.*s cannot be used as an integer",
        (int)t->length, t->start
      );

      // fatal = false
      eval.result = NOX_BOOL_FALSE;
    }

    return eval;
  }

  if (node->type == NOX_AST_IDENTIFIER) {
    NoxObject_token* t = node->data.token;

    // Verification of native types
    if (NoxSemantic_token_equals(t, "bool") ||
        NoxSemantic_token_equals(t, "int")  ||
        NoxSemantic_token_equals(t, "float")||
        NoxSemantic_token_equals(t, "str")) 
    {
      NoxSemantic_create_error(
        NOX_ERROR,
        NOX_ERROR_SEMANTIC,
        NULL,
        t->line, t->column, 
        t->column + t->length,
        "cannot use typename \"%.*s\" in conditional expression", 
        (int)t->length, t->start
      );

      // result = false
      eval.result = NOX_BOOL_FALSE;
      return eval;
    }

    NoxObject_semantic_search_result res =
      NoxSemantic_scope_resolve(t);

    if (res.had_fatal) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "fatal detectado em retorno de 'scope_resolve'\n"
      );

      // result = false
      eval.had_fatal = NOX_BOOL_TRUE;
    }

    else if (!res.found) {
      NoxSemantic_create_error(
        NOX_ERROR,
        NOX_ERROR_SEMANTIC,
        NULL,
        t->line, t->column,
        t->column + t->length,
        "use of undefined identifier \"%.*s\"", 
        (int)t->length, t->start
      );

      // fatal = false
      eval.result = NOX_BOOL_FALSE;
    }

    return eval;
  }

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_FATAL,
    "nó não suportado: %s\n",
    NoxDebug_show_ast_type(node)
  );

  eval.had_fatal = NOX_BOOL_TRUE;
  eval.result = NOX_BOOL_FALSE;
  return eval;
}


/* Conditional expression evaluation */
static inline NoxObject_semantic_result
  NoxSemantic_evaluate_condition
  (const NoxObject_AST_node* node) {

  NoxObject_semantic_result eval;
  eval.had_fatal = NOX_BOOL_TRUE;
  eval.result = NOX_BOOL_FALSE;

  if (!NoxSemantic_self_evaluation(__func__, NOX_BOOL_FALSE))
  { return eval; }

  if (node == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node = NULL\n"
    );

    return eval;
  }

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "========== NODE (needs 'draw' flag) ==========\n"
  );

  NoxDebug_show_ast(node);

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "==============================================\n"
  );

  if (node->type == NOX_AST_BINARY)
    { return NoxSemantic_analyze_binary(node).eval; }

  if (node->type == NOX_AST_IDENTIFIER) {
    NoxObject_semantic_search_result find_res =
      NoxSemantic_scope_resolve(node->data.token);

    if (find_res.had_fatal) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "propagation: busca não pôde ser feita; retornou fatal\n"
      );

      NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
      return eval;
    }

    eval.had_fatal = NOX_BOOL_FALSE;
    if (!find_res.found) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "use of undefined identifier\n"
      );

      if (!NoxSemantic_create_error(
        NOX_ERROR, NOX_ERROR_SEMANTIC,
        NULL,
        node->data.token->line,
        node->data.token->column,
        node->data.token->column +
          node->data.token->length,
        "use of undefined identifier \"%.*s\"",
        node->data.token->length,
        node->data.token->start
      )) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "falha ao criar erro 'use of undeclared identifier'\n"
        );
      }

      eval.result = NOX_BOOL_FALSE;
    }
    else eval.result = NOX_BOOL_TRUE;

    return eval;
  }

  if (node->type == NOX_AST_LITERAL) {
    eval.result = NOX_BOOL_TRUE;
    eval.had_fatal = NOX_BOOL_FALSE;

    switch (node->data.token->literal_type) {
      case NOX_VALUE_TRUE: break;
      case NOX_VALUE_FALSE: break;
      case NOX_VALUE_INT_LITERAL: break;
      case NOX_VALUE_FLOAT_LITERAL: break;
      case NOX_VALUE_STRING_LITERAL:  break;
      case NOX_VALUE_NULL_LITERAL: break;

      default: {
        if (!NoxSemantic_create_error(
          NOX_ERROR, NOX_ERROR_TYPE,
          NULL, node->data.token->line,
          node->data.token->column,
          node->data.token->column +
            node->data.token->length,
          "\"%.*s\" cannot be converted to bool",
          node->data.token->length,
          node->data.token->start
        )) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_FATAL,
            "falha ao criar erro 'cannot be converted to bool'\n"
          );
        }

        eval.result = NOX_BOOL_FALSE;
      }
    }

    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_VERIFY,
      "literal=%s | texto='%.*s'\n",
      NoxDebug_literal_type_name(
        node->data.token->literal_type
      ),
      (int)node->data.token->length,
      node->data.token->start
    );

    return eval;
  }

  if (node->type == NOX_AST_UNARY) {
    NoxObject_semantic_result res = 
      NoxSemantic_evaluate_condition(node->data.unary.operation);

    if (res.had_fatal) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "propagation: erro fatal detectado\n"
      );
      return res;
    }

    eval.result = res.result;
    return eval;
  }

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_FATAL,
    "tipo da ast desconhecido\n"
  );

  eval.had_fatal = NOX_BOOL_TRUE;
  return eval;
}

/* ====================================== */