#pragma once

#include "../aux_files/debug.h"
#include "../aux_files/dynamic_array.h"
#include "../aux_files/globals.h"

#include "../error/error_structures.h"

#include "../structures/ast_structures.h"
#include "../structures/structures.h"
#include "../structures/sema_structures.h"

#include "../semantic_analyzer/sema_all.h"

#include "../var/var.h"

#include <stddef.h>
#include <stdlib.h>

extern NoxObject_semantic_context* NOX_SEMANTIC_CTX;


/* =====================
Pipeline do analisador
===================== */
static inline NoxObject_semantic_result
  NoxSemantic_analyze_all
  (const NoxObject_AST_program* program) {
  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "started\n"
  );

  NoxObject_semantic_result r;
  r.result = NOX_BOOL_FALSE;
  r.had_fatal = NOX_BOOL_TRUE;

  if (program == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "program = NULL\n"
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
        "statement %zu returned fatal\n",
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