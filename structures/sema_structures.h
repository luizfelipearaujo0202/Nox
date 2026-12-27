#pragma once

#include <stddef.h>
#include <string.h>

#include "ast_structures.h"
#include "structures.h"

#include "../var/var.h"

/* ! IMPORTANT ! */
/*
  All arrays here store pointers to stable
  addresses, but you remain responsible for
  each object's lifetime.

  Being the owner means:
    "If you don't provide a destructor,
    everything leaks."
*/

/* Auxiliar function to get function name
without prefix for debug               */
static inline const char*
  NoxSemantic_auxiliar_get_function_name
  (const char* name) {
  const char* prefix = "NoxSemantic_";
  size_t prefix_len = strlen(prefix);

  if (strncmp(name, prefix, prefix_len) == 0) {
    /* 
    "NoxSemantic_example_function"
     ^^^^^^^^^^^^ prefix

    prefix_len = 12
    name + prefix_len advances 12 bytes at the name,
    so:

    name = "NoxSemantic_example_function"
    name + prefix_len = "example_function"
    */
    return name + prefix_len;
  }

  return name;
}

/* Simple macro to reduce the size of calls
of log macro 'NOX_DEBUG_LOG'             */
#define NOX_SEMANTIC_DEBUG_LOG(level, ...) \
do { \
  NOX_DEBUG_LOG(level, "SEMANTIC", \
    NoxSemantic_auxiliar_get_function_name(__func__), \
    __VA_ARGS__\
  ); \
} while (0)

/* ================
Semantic structures
================ */

/* ----- SYMBOLS ----- */
typedef enum {
  NOX_SYMBOL_VARIABLE,
  NOX_SYMBOL_FUNCTION,
  NOX_SYMBOL_PARAMETER
} Nox_SymbolKind;

  typedef
struct {
  const NoxObject_token* name_token;
  size_t name_len;

  Nox_BooleanType is_initialized;
  Nox_BooleanType is_constant;

  Nox_ValueType declared_type;
  Nox_BooleanType explicit_type;

  const NoxObject_token* declaration_token;
  size_t scope_depth;
} NoxObject_semantic_symbol;
/* ------------------- */

/* ------ SCOPE ------ */
  typedef
struct NoxObject_semantic_scope {

  // floor below
  struct NoxObject_semantic_scope* parent;

  // NoxObject_semantic_symbol* array
  NoxObject_dynamic_array* symbols;

  size_t depth; // 0 = global
} NoxObject_semantic_scope;

typedef enum {
  NOX_DECL_RES_ERROR,

  NOX_DECL_RES_DECLARED,
  NOX_DECL_RES_REDECLARED,
  NOX_DECL_RES_REASSIGNED,
  NOX_DECL_RES_INHERITED
} Nox_SemanticDeclarationResult;

  typedef
struct {
  NoxObject_semantic_symbol* symbol;
  Nox_SemanticDeclarationResult status;
  Nox_BooleanType had_fatal;
} NoxObject_semantic_declaration_result;
/* ------------------- */

/* ----- CONTEXT ----- */
  typedef
struct {
  const char* filename;

  // Stack of NoxObject_semantic_scope*.
  // top = count - 1
  NoxObject_dynamic_array* scope_stack;

  NoxObject_error_registry* registry;

  Nox_BooleanType had_fatal;
  size_t loop_depth;
} NoxObject_semantic_context;


/* ---Auxiliar structures--- */
  typedef
struct {
  NoxObject_semantic_symbol* symbol;
  NoxObject_semantic_scope* scope;
  Nox_BooleanType found;
  Nox_BooleanType had_fatal;
} NoxObject_semantic_search_result;

  typedef 
struct {
  Nox_BooleanType had_fatal;
  Nox_BooleanType result;
} NoxObject_semantic_result;

  typedef 
struct NoxObject_semantic_visit_result {
  Nox_ASTNodeType type;
  Nox_ValueType type_inferred; // tipo inferido
  NoxObject_semantic_result eval;

  union {
    // Identifier, literal,
    // break and continue
    Nox_BooleanType token;


    // Unary
    struct {
      Nox_BooleanType token;
      NoxObject_semantic_result operation;
    } unary;


    // Binary
    struct {
      NoxObject_semantic_result left;
      NoxObject_semantic_result right;
      Nox_BooleanType op;
    } binary;


    // Assignment
    struct {
      NoxObject_semantic_result identifier;
      Nox_ValueType identifier_type;

      NoxObject_semantic_result value;
    } assignment;


    // Block
    struct {
      Nox_BooleanType brace_token;
      NoxObject_semantic_result statements;
    } block;


    // If statement
    struct {
      Nox_BooleanType if_token;

      NoxObject_semantic_result condition;
      NoxObject_semantic_result then_branch;

      /* when else doesn't exist,
      the following fields must be
      false */
      Nox_BooleanType else_token;
      NoxObject_semantic_result else_branch;
    } if_statement;


    // For statement
    struct {
      Nox_BooleanType for_token;
      NoxObject_semantic_result init;
      NoxObject_semantic_result condition;
      NoxObject_semantic_result increment;
      NoxObject_semantic_result body;
    } for_statement;


    // While statement
    struct {
      Nox_BooleanType while_token;
      NoxObject_semantic_result condition;
      NoxObject_semantic_result body;
    } while_statement;

  } data;
} NoxObject_semantic_visit_result;
/* ------------------------- */

/* ============= */