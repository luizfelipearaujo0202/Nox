#include "../aux_files/dynamic_array.h"
#include "../aux_files/globals.h"

#include "../structures/ast_structures.h"
#include "../structures/structures.h"
#include "../structures/sema_structures.h"

#include "sema_aux.h"
#include "sema_control.h"

#include "sema_all.h"

/* ------------ If Analysis ------------ */
NoxObject_semantic_visit_result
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
  res.type_inferred = NOX_TYPE_INVALID;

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

  if (!NoxDynaArr_is_valid(node->data.if_statement.then_branch)) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid then branch\n"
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
      "else exists but else_branch = NULL\n"
    );

    res.data.if_statement.else_branch.had_fatal =
      NOX_BOOL_TRUE;

    res.eval.had_fatal = NOX_BOOL_TRUE;

    NoxSemantic_scope_leave();
    return res;
  }

  if (!NoxDynaArr_is_valid(node->data.if_statement.else_branch)) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid else_branch\n"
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
  res.type_inferred = NOX_TYPE_NONE;
  return res;
}
/* ------------------------------------- */