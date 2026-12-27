#include "../aux_files/dynamic_array.h"
#include "../aux_files/globals.h"

#include "../structures/ast_structures.h"
#include "../structures/structures.h"
#include "../structures/sema_structures.h"

#include "sema_aux.h"
#include "sema_control.h"

#include "sema_all.h"

/* ----------- Block Analysis ----------- */
NoxObject_semantic_visit_result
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
  res.type_inferred = NOX_TYPE_NONE;
  return res;
}
/* -------------------------------------- */