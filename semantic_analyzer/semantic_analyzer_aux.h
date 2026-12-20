#pragma once

#include <stdarg.h>

#include "../error/error_structures.h"
#include "../structures/semantic_structures.h"
#include "../structures/structures.h"

#include "semantic_analyzer_control.h"

#include "../aux_files/globals.h"

/* -- Self evaluation ------------------------------- */
static inline Nox_BooleanType
  NoxSemantic_self_evaluation
  ( const char* caller,
    Nox_BooleanType require_global_scope) {
  if (!NoxSemantic_context_is_valid(require_global_scope))
    { 
      NOX_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "SEMANTIC",
        NoxSemantic_auxiliar_get_function_name(caller),
        "invalid context\n"
      );

      return NOX_BOOL_FALSE; 
    }

  return NOX_BOOL_TRUE;
}
/* -------------------------------------------------- */

/* -- Error creation ------------------------------------- */
static inline Nox_BooleanType
NoxSemantic_create_error(
    Nox_ErrorSeverity severity,
    Nox_ErrorType type,
    NoxObject_error_note* note,
    int line,
    int c_start,
    int c_end,
    const char* format,
    ...
) {
  if (!NoxSemantic_self_evaluation(__func__, NOX_BOOL_FALSE))
    { return NOX_BOOL_FALSE; }
  if (format == NULL)
    { return NOX_BOOL_FALSE; }

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "line=%d | col=%d-%d | type=%d | fmt='%s'\n",
    line, c_start, c_end, (int)type, format
  );

  if (note != NULL && !NoxError_note_is_valid(note))
    { return NOX_BOOL_FALSE; }

  char msg[512];
  va_list args;
  va_start(args, format);
  vsnprintf(msg, sizeof(msg), format, args);
  va_end(args);

  NoxObject_error* e = NoxError_create(
    NOX_SEMANTIC_CTX->filename,
    type, severity,
    msg,
    line, c_start, c_end,
    note
  );
  if (e == NULL)
    { return NOX_BOOL_FALSE; }

  Nox_BooleanType res = NOX_BOOL_TRUE;

  if (!NoxError_register(
    NOX_SEMANTIC_CTX->registry,
    e
  )) { res = NOX_BOOL_FALSE; }

  NoxError_free(e);

  return res;
}
/* ------------------------------------------------------- */

/* Compara um token com uma string C respeitando
o tamanho (tokens não são null-terminated).     */
static inline Nox_BooleanType
  NoxSemantic_token_equals
  (const NoxObject_token* t, const char* s) {
  if (t == NULL || t->start == NULL || s == NULL)
    { return NOX_BOOL_FALSE; }

  size_t len = strlen(s);

  return (t->length == len &&
    memcmp(t->start, s, len) == 0)
    ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;
}

/* Aritmética aceita int, float e bool
(o executor trata bool como 0/1).      */
static inline Nox_BooleanType
  NoxSemantic_type_is_number
  (Nox_ValueType type) {
  return (
    type == NOX_INT_VALUE ||
    type == NOX_FLOAT_VALUE
  ) ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;
}

static inline Nox_ValueType
  NoxSemantic_get_type
  (const NoxObject_AST_node* node) {
  if (node == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node = NULL\n"
    );

    return NOX_INVALID_VALUE;
  }

  switch (node->type) {
    case NOX_AST_LITERAL: {
      if (node->data.token == NULL) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "literal token = NULL\n"
        );

        return NOX_INVALID_VALUE;
      }

      switch (node->data.token->literal_type) {
        case NOX_VALUE_INT_LITERAL:
          return NOX_INT_VALUE;

        case NOX_VALUE_FLOAT_LITERAL: 
          return NOX_FLOAT_VALUE;

        case NOX_VALUE_STRING_LITERAL:
          return NOX_STRING_VALUE;

        case NOX_VALUE_TRUE:     // fallthrough
        case NOX_VALUE_FALSE:// <-- to here
          return NOX_BOOL_VALUE;
        
        case NOX_VALUE_NULL_LITERAL:
          return NOX_NULL_VALUE;

        case NOX_VALUE_NONE:
          return NOX_NONE_VALUE;

        default:
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_FATAL,
            "tipo literal desconhecido\n"
          );
          return NOX_INVALID_VALUE;
      }
    }

    case NOX_AST_IDENTIFIER: {
      if (node->data.token == NULL) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "identifier token = NULL\n"
        );

        return NOX_INVALID_VALUE;
      }

      NoxObject_semantic_search_result search =
        NoxSemantic_scope_resolve(node->data.token);

      if (search.had_fatal) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "fatal detectado durante busca do identifier\n"
        );

        return NOX_INVALID_VALUE;
      }

      if (!search.found) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "identifier não encontrado\n"
        );

        return NOX_INVALID_VALUE;
      }

      return search.symbol->declared_type;
    }

    case NOX_AST_BINARY: {
      if (node->data.binary.left == NULL ||
          node->data.binary.right == NULL) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "binary com operando NULL\n"
        );

        return NOX_INVALID_VALUE;
      }

      const Nox_ValueType left =
        NoxSemantic_get_type(node->data.binary.left);

      const Nox_ValueType right =
        NoxSemantic_get_type(node->data.binary.right);

      if (left == NOX_INVALID_VALUE ||
          right == NOX_INVALID_VALUE) {
        return NOX_INVALID_VALUE;
      }

      switch (node->data.binary.op) {
        /* Comparação e lógica sempre produzem bool */
        case NOX_AST_EQUAL:
        case NOX_AST_NOT_EQUAL:
        case NOX_AST_LESS:
        case NOX_AST_GREATER:
        case NOX_AST_LESS_EQUAL:
        case NOX_AST_GREATER_EQUAL:
        case NOX_AST_AND:
        case NOX_AST_OR:
          return NOX_BOOL_VALUE;

        /* Módulo é sempre inteiro (executor trunca) */
        case NOX_AST_MODULE:
          if (!NoxSemantic_type_is_number(left) ||
              !NoxSemantic_type_is_number(right)) {
            return NOX_INVALID_VALUE;
          }
          return NOX_INT_VALUE;

        /* Aritmética: float contamina, senão int */
        case NOX_AST_PLUS:
        case NOX_AST_MINUS:
        case NOX_AST_MULTIPLY:
        case NOX_AST_DIVIDE:
          if (!NoxSemantic_type_is_number(left) ||
              !NoxSemantic_type_is_number(right)) {
            return NOX_INVALID_VALUE;
          }

          return (
            left == NOX_FLOAT_VALUE ||
            right == NOX_FLOAT_VALUE
          ) ? NOX_FLOAT_VALUE : NOX_INT_VALUE;

        default:
          return NOX_INVALID_VALUE;
      }
    }

    case NOX_AST_UNARY: {
      if (node->data.unary.operation == NULL) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "unary com operando NULL\n"
        );

        return NOX_INVALID_VALUE;
      }

      const Nox_ValueType operand =
        NoxSemantic_get_type(node->data.unary.operation);

      if (operand == NOX_INVALID_VALUE ||
          operand == NOX_NONE_VALUE) {
        return NOX_INVALID_VALUE;
      }

      switch (node->data.unary.operand) {
        /* '!' sempre produz bool */
        case NOX_AST_NOT:
          return NOX_BOOL_VALUE;

        /* '-' preserva float; o resto vira int */
        case NOX_AST_MINUS:
          if (!NoxSemantic_type_is_number(operand)) {
            return NOX_INVALID_VALUE;
          }

          return operand == NOX_FLOAT_VALUE
            ? NOX_FLOAT_VALUE : NOX_INT_VALUE;

        default:
          return NOX_INVALID_VALUE;
      }
    }

    case NOX_AST_ASSIGNMENT: {
      if (node->data.assignment.identifier == NULL ||
          node->data.assignment.value == NULL) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "assignment com campo NULL\n"
        );

        return NOX_INVALID_VALUE;
      }

      /* Com tipo explícito, o tipo é o declarado */
      if (node->data.assignment.explicit_type) {
        return node->data.assignment.type;
      }

      /* Sem tipo explícito, herda o tipo do valor */
      return NoxSemantic_get_type(
        node->data.assignment.value
      );
    }

    default:
      return NOX_INVALID_VALUE;
  }
}