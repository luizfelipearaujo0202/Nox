#include "../aux_files/globals.h"

#include "../error/error_structures.h"

#include "../structures/ast_structures.h"
#include "../structures/structures.h"
#include "../structures/sema_structures.h"

#include "sema_aux.h"
#include "sema_control.h"

#include "sema_all.h"

/* -------- Assignment Analysis -------- */
NoxObject_semantic_visit_result
  NoxSemantic_analyze_assignment
  (const NoxObject_AST_node* node) {
  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "started\n"
  );

  NoxObject_semantic_visit_result res;

  memset(
    &res,
    0,
    sizeof(res)
  );

  res.type = NOX_AST_ASSIGNMENT;

  memset(
    &res.data.assignment,
    0,
    sizeof(res.data.assignment)
  );

  NoxObject_AST_node* ident =
    node->data.assignment.identifier;
  NoxObject_AST_node* value =
    node->data.assignment.value;

  if (
    ident == NULL ||
    value == NULL ||
    ident->type != NOX_AST_IDENTIFIER ||
    ident->data.token == NULL
  ) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "assignment with invalid LHS/RHS\n"
    );

    res.eval.had_fatal = NOX_BOOL_TRUE;
    return res;
  }

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "RHS type: %s | LHS type: %s\n",
    NoxDebug_show_ast_type(ident),
    NoxDebug_show_ast_type(value)
  );

  /* LHS não é "uso": não dispara undeclared.
  Resolve só pra saber se já existe e qual o tipo. */
  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "resolving identifier\n"
  );
  NoxObject_semantic_search_result search =
    NoxSemantic_scope_resolve(ident->data.token);

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "found=%s | fatal=%s",
    search.found ? "true" : "false",
    search.had_fatal ? "true" : "false"
  );

  if (search.found) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_INFO,
      "", "",
      " | is_const=%s | identifier=%.*s | decl_t=%s | expl_t=%s",
      search.symbol->is_constant ? "true" : "false",
      (int)search.symbol->name_token->length,
      search.symbol->name_token->start,
      NoxDebug_value_type_name_lower(search.symbol->declared_type),
      search.symbol->explicit_type ? "true" : "false"
    );
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "", "","\n"
  );

  if (search.had_fatal) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "detected fatal in 'scope_resolve' at LHS\n"
    );

    res.eval.had_fatal = NOX_BOOL_TRUE;
    return res;
  }


  // Try to modify constant
  if (
      search.found && 
      search.symbol->is_constant &&
      search.symbol->is_initialized
    ) {
    NoxObject_error_note* note = NULL;

    if (search.found &&
        search.symbol->declaration_token != NULL) {
      note = NoxError_create_note(
        "previously defined here:",
        search.symbol->declaration_token->line,
        1, 0
      );
    }

    if (!NoxSemantic_create_error(
      NOX_ERROR, NOX_ERROR_SEMANTIC,
      note,
      ident->data.token->line,
      1, 0,
      "constant \"%.*s\" is not reassignable",
      ident->data.token->length,
      ident->data.token->start
    )) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "failure while creating constant reassign error\n"
      );
    }

    return res;
  }

  res.data.assignment.identifier.had_fatal =
    NOX_BOOL_FALSE;
  res.data.assignment.identifier.result =
    NOX_BOOL_TRUE;

  res.data.assignment.identifier_type =
    search.found
    ? search.symbol->declared_type
    : NOX_NONE_VALUE;

  /* Avalia o lado direito */
  NoxObject_semantic_visit_result value_eval =
    NoxSemantic_visit(value);

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "value evaluation: result=%s | fatal=%s | type=%s\n",
    value_eval.eval.result ? "true" : "false",
    value_eval.eval.had_fatal ? "true" : "false",
    NoxDebug_ast_type_name(value_eval.type)
  );

  res.data.assignment.value = value_eval.eval;

  if (value_eval.eval.had_fatal) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "detected fatal in assignment.value\n"
    );

    res.eval.had_fatal = NOX_BOOL_TRUE;
    return res;
  }

  Nox_BooleanType ok = value_eval.eval.result;
  Nox_ValueType value_type = value_eval.type_inferred;

  if (value_type == NOX_NONE_VALUE ||
      value_type == NOX_INVALID_VALUE) {
    value_type = NoxSemantic_get_type(value);

    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_INFO,
      "value_type: %s -> %s (fallback)\n",
      NoxDebug_value_type_name(value_eval.type_inferred),
      NoxDebug_value_type_name(value_type)
    );
  }

  /*
  Alvo é fixo se este assignment tem '| tipo |'
  ou se o símbolo existente já foi declarado
  com tipo explícito.
  */
  Nox_BooleanType target_is_fixed =
    node->data.assignment.explicit_type ||
    (search.found && search.symbol->explicit_type)
    ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

  Nox_ValueType target_type =
    node->data.assignment.explicit_type
    ? node->data.assignment.type
    : (search.found
      ? search.symbol->declared_type
      : NOX_NONE_VALUE);

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "target_is_fixed=%s | target_type=%s\n",
    target_is_fixed ? "true" : "false",
    NoxDebug_value_type_name_lower(target_type)
  );

  if (target_is_fixed) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_INFO,
      "type check: %s -> %s | compatible=%s\n",
      NoxDebug_value_type_name(value_type),
      NoxDebug_value_type_name(target_type),
      value_type != NOX_INVALID_VALUE &&
      value_type != NOX_NONE_VALUE &&
      value_type != target_type
      ? "false" : "true"
    );
  }

  if (
    target_is_fixed &&
    value_type != NOX_INVALID_VALUE &&
    value_type != NOX_NONE_VALUE &&
    value_type != NOX_NULL_VALUE &&
    value_type != target_type
  ) {
    const NoxObject_token* err_token =
      NoxAST_get_first_token(value);

    if (err_token == NULL)
      { err_token = ident->data.token; }

    NoxObject_error_note* note = NULL;

    if (search.found &&
        search.symbol->declaration_token != NULL) {
      note = NoxError_create_note(
        "declared previously here:",
        search.symbol->declaration_token->line,
        search.symbol->declaration_token->column,
        search.symbol->declaration_token->column +
          search.symbol->declaration_token->length
      );
    }

    if (!NoxSemantic_create_error(
      NOX_ERROR, NOX_ERROR_TYPE,
      note,
      err_token->line,
      err_token->column,
      0,
      "cannot assign type %s to variable \"%.*s\" of type %s",
      NoxDebug_value_type_name_lower(value_type),
      (int)ident->data.token->length,
      ident->data.token->start,
      NoxDebug_value_type_name_lower(target_type)
    )) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "failure while creating type mismatch error\n"
      );
    }

    ok = NOX_BOOL_FALSE;
  }

  /* Declara/atualiza o símbolo no escopo atual */
  Nox_ValueType decl_type =
    node->data.assignment.explicit_type
    ? node->data.assignment.type
    : value_type;

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "declaring identifier \"%.*s\" | decl_type=%s\n",
    (int)ident->data.token->length,
    ident->data.token->start,
    NoxDebug_value_type_name_lower(decl_type)
  );

  NoxObject_semantic_declaration_result decl =
    NoxSemantic_scope_declare(
      ident->data.token,
      ident->data.token,
      decl_type,
      node->data.assignment.explicit_type
    );

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "decl res: fatal=%s | status=%s | symbol=%s\n",
    decl.had_fatal ? "true" : "false",
    NoxDebug_show_declaration_result(decl.status),
    decl.symbol != NULL ? "OK" : "NULL"
  );

  if (decl.had_fatal) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "detected fatal in 'scope_declare'\n"
    );

    res.eval.had_fatal = NOX_BOOL_TRUE;
    return res;
  }

  if (decl.status == NOX_DECL_RES_REDECLARED)
    { ok = NOX_BOOL_FALSE; }

  if (decl.symbol != NULL) {
    decl.symbol->is_initialized =
      (
        ok &&
        value_type != NOX_NONE_VALUE &&
        value_type != NOX_INVALID_VALUE
      )
      ? NOX_BOOL_TRUE
      : NOX_BOOL_FALSE;
  }

  decl.symbol->is_constant = node->data.assignment.is_constant;

  /*
  Variável sem tipo explícito guarda o tipo
  inferido no próprio símbolo, pra próximas
  expressões conseguirem resolver.
  */
  if (decl.symbol != NULL &&
      !decl.symbol->explicit_type &&
      value_type != NOX_INVALID_VALUE &&
      value_type != NOX_NONE_VALUE) {
    decl.symbol->declared_type = value_type;
  }

  res.type_inferred = value_type;
  res.eval.result = ok;
  return res;
}
/* ------------------------------------- */
