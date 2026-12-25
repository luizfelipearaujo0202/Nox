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

extern NoxObject_semantic_context* NOX_SEMANTIC_CTX;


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

/* -------- Identifier Analysis -------- */
NoxObject_semantic_visit_result
  NoxSemantic_analyze_identifier
  (const NoxObject_AST_node* node);
/* ------------------------------------- */


/* ---------- Literal Analysis ---------- */
NoxObject_semantic_visit_result
  NoxSemantic_analyze_literal
  (const NoxObject_AST_node* node);
/* -------------------------------------- */


/* ----------- Unary Analysis ----------- */
NoxObject_semantic_visit_result
  NoxSemantic_analyze_unary
  (const NoxObject_AST_node* node);
/* -------------------------------------- */


/* ---------- Binary Analysis ---------- */
NoxObject_semantic_visit_result
  NoxSemantic_analyze_binary
  (const NoxObject_AST_node* node);
/* ------------------------------------- */


/* -------- Assignment Analysis -------- */
NoxObject_semantic_visit_result
  NoxSemantic_analyze_assignment
  (const NoxObject_AST_node* node);
/* ------------------------------------- */


/* ----------- Block Analysis ----------- */
NoxObject_semantic_visit_result
  NoxSemantic_analyze_block
  (const NoxObject_AST_node* node);
/* -------------------------------------- */


/* ------------ If Analysis ------------ */
NoxObject_semantic_visit_result
  NoxSemantic_analyze_if_statement
  (const NoxObject_AST_node* node);
/* ------------------------------------- */


/* ----------- While Analysis ----------- */
NoxObject_semantic_visit_result
  NoxSemantic_analyze_while_statement
  (const NoxObject_AST_node* node);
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