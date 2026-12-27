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

  res.eval.had_fatal = NOX_BOOL_FALSE;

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

  else if (cond_res.type_inferred != NOX_TYPE_BOOL) {
    const NoxObject_token* cond_token =
      NoxAST_get_first_token(node->data.while_statement.condition);

    if (!NoxSemantic_create_error(
      NOX_ERROR, NOX_ERROR_TYPE,
      NULL,
      (cond_token != NULL 
        ? cond_token->line
        : node->data.while_statement.while_token->line),
      (cond_token != NULL 
        ? cond_token->column
        : node->data.while_statement.while_token->column),
      0,
      "condition must be a boolean, got %s",
      NoxDebug_value_type_name_lower(cond_res.type_inferred)
    )) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "failure while creating condition not boolean error\n"
      );

      res.eval.had_fatal = NOX_BOOL_TRUE;
    }
    return res;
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
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "cannot enter the scope\n"
    );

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
  res.type_inferred = NOX_TYPE_NONE;
  return res;
}
/* -------------------------------------- */

/* ------------ For Analysis ------------ */
NoxObject_semantic_visit_result
  NoxSemantic_analyze_for_statement
  (const NoxObject_AST_node* node) {
  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "started\n"
  );

  NoxObject_semantic_visit_result res;
  memset(
    &res.eval,
    0,
    sizeof(res.eval)
  );

  memset(
    &res.data.for_statement,
    0,
    sizeof(res.data.for_statement)
  );

  res.eval.had_fatal = NOX_BOOL_TRUE;
  res.type = NOX_AST_FOR;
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

  if (node->type != NOX_AST_FOR) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node->type != NOX_AST_FOR\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    // fatal = true
    // result = false
    return res;
  }

  res.eval.had_fatal = NOX_BOOL_FALSE;

  // token analysis
  if (node->data.for_statement.for_token == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "for_token = NULL\n"
    );

    res.eval.had_fatal = NOX_BOOL_TRUE;
    return res;
  }

  res.data.for_statement.for_token = NOX_BOOL_TRUE;

  Nox_BooleanType ok = NOX_BOOL_TRUE;

  if (!NoxSemantic_scope_enter()) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "cannot enter for scope\n"
    );

    res.eval.had_fatal = NOX_BOOL_TRUE;
    return res;
  }

  // init analysis
  if (node->data.for_statement.init != NULL) {
    NoxObject_semantic_visit_result init =
      NoxSemantic_visit(node->data.for_statement.init);

    res.data.for_statement.init = init.eval;

    ok = (ok && init.eval.result)
      ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

    if (init.eval.had_fatal) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "propagation: init returned fatal\n"
      );

      res.data.for_statement.init.had_fatal = NOX_BOOL_TRUE;
      // init fatal = false

      res.eval.had_fatal = NOX_BOOL_TRUE;
      // result = false

      NoxSemantic_scope_leave();
      return res;
    }

    if (!init.eval.result) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "init returned false\n"
      );
    }
  }

  // condition analysis
  if (node->data.for_statement.condition != NULL) {
    NoxObject_semantic_visit_result cond =
      NoxSemantic_visit(node->data.for_statement.condition);

    res.data.for_statement.condition = cond.eval;

    ok = (ok && cond.eval.result)
      ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

    if (cond.eval.had_fatal) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "propagation: condition returned fatal\n"
      );

      res.data.for_statement.condition.had_fatal = NOX_BOOL_TRUE;
      // condition result = false

      res.eval.had_fatal = NOX_BOOL_TRUE;
      // result = false

      NoxSemantic_scope_leave();
      return res;
    }

    if (!cond.eval.result) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "condition returned false\n"
      );
    }

    else if (cond.type_inferred != NOX_TYPE_BOOL) {
      const NoxObject_token* cond_token =
        NoxAST_get_first_token
          (node->data.for_statement.condition);

      if (!NoxSemantic_create_error(
        NOX_ERROR, NOX_ERROR_TYPE,
        NULL,
        (cond_token != NULL 
          ? cond_token->line
          : node->data.for_statement.for_token->line),
        (cond_token != NULL 
          ? cond_token->column
          : node->data.for_statement.for_token->column),
        0,
        "condition must be a boolean, got %s",
        NoxDebug_value_type_name_lower(cond.type_inferred)
      )) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "failure while creating condition not boolean error\n"
        );

        res.eval.had_fatal = NOX_BOOL_TRUE;
      }

      res.data.for_statement.condition.result = NOX_BOOL_FALSE;
      return res;
    }
  }

  // increment analysis
  if (node->data.for_statement.increment != NULL) {
    NoxObject_semantic_visit_result inc =
      NoxSemantic_visit(node->data.for_statement.increment);

    res.data.for_statement.increment = inc.eval;

    ok = (ok && inc.eval.result)
      ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

    if (inc.eval.had_fatal) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "propagation: increment returned fatal\n"
      );

      res.data.for_statement.increment.had_fatal = NOX_BOOL_TRUE;
      // increment result = false

      res.eval.had_fatal = NOX_BOOL_TRUE;
      // result = false

      NoxSemantic_scope_leave();
      return res;
    }

    if (!inc.eval.result) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "increment returned false\n"
      );
    }
  }

  // body
  if (node->data.for_statement.body == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "body = NULL\n"
    );

    res.data.for_statement.body.had_fatal =
      NOX_BOOL_TRUE;

    res.eval.had_fatal = NOX_BOOL_TRUE;
    NoxSemantic_scope_leave();
    return res;
  }

  if (!NoxSemantic_scope_enter()) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "cannot enter body scope\n"
    );

    res.eval.had_fatal = NOX_BOOL_TRUE;
    NoxSemantic_scope_leave();
    return res;
  }

  size_t count =
    node->data.for_statement.body->count;

  Nox_BooleanType body_ok = NOX_BOOL_TRUE;

  /* Dentro do laço, break/continue passam a ser válidos */
  if (NOX_SEMANTIC_CTX != NULL)
    { NOX_SEMANTIC_CTX->loop_depth++; }

  for (size_t i = 0; i < count; i++) {
    NoxObject_AST_node* n =
      *(NoxObject_AST_node**)
      NoxDynaArr_get
      (node->data.for_statement.body, i);

    if (n == NULL) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "body: node %zu = NULL\n",
        i
      );

      res.data.for_statement.body.had_fatal =
        NOX_BOOL_TRUE;

      res.eval.had_fatal = NOX_BOOL_TRUE;

      if (NOX_SEMANTIC_CTX != NULL)
        { NOX_SEMANTIC_CTX->loop_depth--; }

      NoxSemantic_scope_leave(); // body scope
      NoxSemantic_scope_leave(); // for scope
      return res;
    }

    NoxObject_semantic_visit_result visit_res =
      NoxSemantic_visit(n);

    if (visit_res.eval.had_fatal) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "propagation: body: visit of node %zu returned fatal\n",
        i
      );

      res.data.for_statement.body.had_fatal =
        NOX_BOOL_TRUE;

      res.eval.had_fatal = NOX_BOOL_TRUE;

      if (NOX_SEMANTIC_CTX != NULL)
        { NOX_SEMANTIC_CTX->loop_depth--; }

      NoxSemantic_scope_leave(); // body scope
      NoxSemantic_scope_leave(); // for scope
      return res;
    }

    if (!visit_res.eval.result) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "body: visit of node %zu returned false\n",
        i
      );

      body_ok = NOX_BOOL_FALSE;
    }
  }

  if (NOX_SEMANTIC_CTX != NULL)
    { NOX_SEMANTIC_CTX->loop_depth--; }

  NoxSemantic_scope_leave(); // body scope
  NoxSemantic_scope_leave(); // for scope

  res.data.for_statement.body.result = body_ok;
  ok = (ok && body_ok) ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

  res.eval.result = ok;
  res.type_inferred = NOX_TYPE_NONE;
  return res;
}
/* -------------------------------------- */