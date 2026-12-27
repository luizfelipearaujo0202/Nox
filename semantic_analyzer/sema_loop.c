#include "../aux_files/dynamic_array.h"
#include "../aux_files/globals.h"

#include "../structures/ast_structures.h"
#include "../structures/structures.h"
#include "../structures/sema_structures.h"

#include "sema_aux.h"
#include "sema_control.h"

#include "sema_all.h"

/* ----------- While Analysis ----------- */
NoxObject_semantic_visit_result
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