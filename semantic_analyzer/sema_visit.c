#include "../aux_files/globals.h"

#include "../structures/ast_structures.h"
#include "../structures/structures.h"
#include "../structures/sema_structures.h"

#include "sema_all.h"

#include <stddef.h>

extern NoxObject_semantic_context* NOX_SEMANTIC_CTX;

NoxObject_semantic_visit_result
  NoxSemantic_visit
  (const NoxObject_AST_node* node) {
  NoxObject_semantic_visit_result res;
  memset(&res, 0, sizeof(res));
  res.eval.result = NOX_BOOL_FALSE;
  res.eval.had_fatal = NOX_BOOL_FALSE;
  res.type_inferred = NOX_TYPE_NONE;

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

    // ------------------FOR------------------
    case NOX_AST_FOR: {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "iniciando analyze_for_statement\n"
      );
      return NoxSemantic_analyze_for_statement(node);
    }

    // -----------------WHILE-----------------
    case NOX_AST_WHILE: {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "iniciando analyze_while_statement\n"
      );
      return NoxSemantic_analyze_while_statement(node);
    }

    default: break;
  }

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_FATAL,
    "tipo da AST (%s) não suportado\n",
    NoxDebug_show_ast_type(node)
  );
  res.eval.had_fatal = NOX_BOOL_TRUE;
  return res;
}