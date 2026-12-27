#pragma once

#include "../aux_files/dynamic_array.h"
#include "../aux_files/globals.h"

#include "../error/error_structures.h"

#include "../structures/ast_structures.h"
#include "../structures/structures.h"
#include "../structures/sema_structures.h"

#include "../semantic_analyzer/sema_aux.h"
#include "../semantic_analyzer/sema_control.h"
#include "../semantic_analyzer/sema_eval.h"

/* Global context for all the analyzer */
extern NoxObject_semantic_context* NOX_SEMANTIC_CTX;

#include <stddef.h>
#include <stdlib.h>

/* ================ AUXILIAR =============== */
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
/* ========================================= */


/*=========================================
========= AUXILIAR VISIT FUNCTION =========
=========================================*/

/*------------------------------------------------------
~~ brief ~~

Visit function is responsible for recursively analyzing
each AST node and performing semantic validation.
------------------------------------------------------*/
NoxObject_semantic_visit_result
  NoxSemantic_visit
  (const NoxObject_AST_node* node);
/*=======================================*/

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

NoxObject_semantic_visit_result
  NoxSemantic_analyze_identifier
  (const NoxObject_AST_node* node);

NoxObject_semantic_visit_result
  NoxSemantic_analyze_literal
  (const NoxObject_AST_node* node);




NoxObject_semantic_visit_result
  NoxSemantic_analyze_unary
  (const NoxObject_AST_node* node);

NoxObject_semantic_visit_result
  NoxSemantic_analyze_binary
  (const NoxObject_AST_node* node);




NoxObject_semantic_visit_result
  NoxSemantic_analyze_assignment
  (const NoxObject_AST_node* node);




NoxObject_semantic_visit_result
  NoxSemantic_analyze_block
  (const NoxObject_AST_node* node);




NoxObject_semantic_visit_result
  NoxSemantic_analyze_if_statement
  (const NoxObject_AST_node* node);

NoxObject_semantic_visit_result
  NoxSemantic_analyze_for_statement
  (const NoxObject_AST_node* node);

NoxObject_semantic_visit_result
  NoxSemantic_analyze_while_statement
  (const NoxObject_AST_node* node);