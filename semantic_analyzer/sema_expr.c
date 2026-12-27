#include "../aux_files/globals.h"

#include "../error/error_structures.h"

#include "../structures/ast_structures.h"
#include "../structures/structures.h"
#include "../structures/sema_structures.h"

#include "sema_aux.h"
#include "sema_control.h"
#include "sema_eval.h"

#include "sema_all.h"

/* -------- Identifier Analysis -------- */
NoxObject_semantic_visit_result
  NoxSemantic_analyze_identifier
  (const NoxObject_AST_node* node) {
  
  NoxObject_semantic_visit_result res;
  memset(
    &res.eval,
    0,
    sizeof(res.eval)
  );

  res.type_inferred = NOX_TYPE_INVALID;
  res.data.token = NOX_BOOL_FALSE;

  if (node == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node = NULL\n"
    );

    res.eval.had_fatal = NOX_BOOL_TRUE;
    return res;
  }

  res.type = node->type;

  if (node->type != NOX_AST_IDENTIFIER) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "análise de identificador AST inválida (%s)\n",
      NoxDebug_show_ast_type(node)
    );

    res.eval.had_fatal = NOX_BOOL_TRUE;
    return res;
  }

  const NoxObject_token* t = node->data.token;

  if (t == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "identifier token = NULL\n"
    );

    res.eval.had_fatal = NOX_BOOL_TRUE;
    return res;
  }

  /* Nomes de tipo não são valores */
  if (NoxSemantic_token_equals(t, "bool") ||
      NoxSemantic_token_equals(t, "int") ||
      NoxSemantic_token_equals(t, "float") ||
      NoxSemantic_token_equals(t, "str")) {
    if (!NoxSemantic_create_error(
      NOX_ERROR, NOX_ERROR_SEMANTIC,
      NULL,
      t->line, t->column, t->column + t->length,
      "cannot use typename \"%.*s\" in conditional expression",
      (int)t->length, t->start
    )) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "falha ao criar erro de typename usado como valor\n"
      );
    }

    res.data.token = NOX_BOOL_TRUE;
    return res;
  }

  NoxObject_semantic_search_result search =
    NoxSemantic_scope_resolve((NoxObject_token*)t);

  if (search.had_fatal) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "fatal detectado em 'scope_resolve'\n"
    );

    res.eval.had_fatal = NOX_BOOL_TRUE;
    return res;
  }

  res.data.token = NOX_BOOL_TRUE;

  if (!search.found) {
    if (!NoxSemantic_create_error(
      NOX_ERROR, NOX_ERROR_SEMANTIC,
      NULL,
      t->line, t->column, t->column + t->length,
      "use of undeclared identifier \"%.*s\"",
      (int)t->length, t->start
    )) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "falha ao criar erro 'use of undeclared identifier'\n"
      );
    }

    res.type_inferred = NOX_TYPE_INVALID;
    return res;
  }

  /* use of undefined identifier */
  if (!search.symbol->is_initialized) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_TRACE,
      "use of undeclared identifier"
    );

    if (search.symbol->name_token != NULL) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        " \"%.*s\"",
        (int)search.symbol->name_token->length,
        search.symbol->name_token->start
      );
    }

    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_TRACE,
      "\n"
    );

    NoxObject_error_note* note = NULL;

    if (search.symbol->declaration_token != NULL) {
      note = NoxError_create_note(
        "declared here:",
        search.symbol->declaration_token->line,
        search.symbol->declaration_token->column,
        0
      );

      if (note == NULL) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "failure while creating 'declared here' note\n"
        );
      }
    }

    if (!NoxSemantic_create_error(
      NOX_ERROR, NOX_ERROR_SEMANTIC,
      note,
      t->line, t->column, t->column + t->length,
      "use of undefined identifier \"%.*s\"",
      (int)t->length, t->start
    )) {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "failure while creating 'use of undefined identifier' error\n"
      );
    }

    res.type_inferred = NOX_TYPE_INVALID;
    return res;
  }

  res.type_inferred = search.symbol->declared_type;
  res.eval.result = NOX_BOOL_TRUE;
  return res;
}
/* ------------------------------------- */


/* ---------- Literal Analysis ---------- */
NoxObject_semantic_visit_result
  NoxSemantic_analyze_literal
  (const NoxObject_AST_node* node) {
  NoxObject_semantic_visit_result eval;
  memset(
    &eval.eval,
    0,
    sizeof(eval.eval)
  );

  eval.eval.had_fatal = NOX_BOOL_TRUE;
  eval.type = NOX_AST_LITERAL;
  eval.type_inferred = NOX_TYPE_INVALID;

  eval.data.token = NOX_BOOL_FALSE;

  if (!NoxSemantic_self_evaluation(__func__, NOX_BOOL_FALSE))
  { return eval; }

  if (node == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node = NULL\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    // fatal = true
    // result = false
    return eval;
  }

  if (node->type != NOX_AST_LITERAL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node->type != NOX_AST_LITERAL\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    // fatal = true
    // result = false
    return eval;
  }

  if (node->data.token == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "token = NULL\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    // fatal = true
    // result = false
    return eval;
  }

  // Parser can create placeholders for declaration (decl)
  if (node->data.token->literal_type != NOX_TOKEN_LIT_NONE &&
      node->data.token->start == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "token->start = NULL\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    // fatal = true
    // result = false
    return eval;
  }

  eval.type_inferred = NoxSemantic_get_type(node);

  eval.data.token = NOX_BOOL_TRUE;

  eval.eval.had_fatal = NOX_BOOL_FALSE;
  eval.eval.result = NOX_BOOL_TRUE;

  return eval;
}
/* -------------------------------------- */


/* ----------- Unary Analysis ----------- */
NoxObject_semantic_visit_result
  NoxSemantic_analyze_unary
  (const NoxObject_AST_node* node) {

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "iniciado\n"
  );

  NoxObject_semantic_visit_result eval;
  memset(
    &eval.eval,
    0,
    sizeof(eval.eval)
  );

  eval.eval.had_fatal = NOX_BOOL_TRUE;
  eval.type = NOX_AST_UNARY;
  eval.type_inferred = NOX_TYPE_INVALID;

  memset(
    &eval.data.unary,
    0,
    sizeof(eval.data.unary)
  );

  if (!NoxSemantic_self_evaluation(__func__, NOX_BOOL_TRUE))
  { return eval; }

  if (node == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node = NULL\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    // fatal = true
    // result = false
    return eval;
  }

  if (node->type != NOX_AST_UNARY) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node->type != NOX_AST_UNARY\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    // fatal = true
    // result = false
    return eval;
  }
  
  Nox_BooleanType token =
    node->data.unary.token != NULL
    ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "token: %s\n",
    token ? "true" : "false"
  );

  eval.eval.had_fatal = NOX_BOOL_FALSE;

  // operation evaluation
  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "evaluating operation\n"
  );

  NoxObject_semantic_visit_result operation_eval =
    NoxSemantic_visit(node->data.unary.operation);

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "operation evaluation: res=%s | fatal=%s\n",
    operation_eval.eval.result ? "true" : "false",
    operation_eval.eval.had_fatal ? "true" : "false"
  );

  eval.data.unary.operation = operation_eval.eval;
  eval.data.unary.token = token;

  if (operation_eval.eval.had_fatal) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "fatal detectado em unary.operation\n"
    );

    // eval.eval.result = false
    eval.eval.had_fatal = NOX_BOOL_TRUE;
  }

  if (!token) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "token = NULL\n"
    );

    // eval.eval.result = false
    eval.eval.had_fatal = NOX_BOOL_TRUE;
  }
  if (eval.eval.had_fatal) return eval;

  switch (node->data.unary.operand) {
    case NOX_AST_OP_NOT: {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_INFO,
        "operand: %s | operation type: %s | operation type inferred: %s\n",
        NoxDebug_show_ast_operator(node->data.unary.operand),
        NoxDebug_show_ast_type(node->data.unary.operation),
        NoxDebug_value_type_name_lower(operation_eval.type_inferred)
      );

      if (operation_eval.type == NOX_AST_LITERAL &&
          operation_eval.type_inferred != NOX_TYPE_BOOL) {
        if (!NoxSemantic_create_error(
          NOX_ERROR, NOX_ERROR_SEMANTIC,
          NULL,
          node->data.unary.operation->data.token->line,
          node->data.unary.operation->data.token->column ,
          node->data.unary.operation->data.token->column +
            node->data.unary.operation->data.token->length,
          "operator \"not\" requires a boolean operand, got %s",
          NoxDebug_literal_type_name_lower(
            node->data.unary.operation->data.token->literal_type
          )
        )) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "failure while creating type mismatch error\n"
          );

          eval.eval.had_fatal = NOX_BOOL_TRUE;
        }

        return eval;
      }

      if (operation_eval.type == NOX_AST_IDENTIFIER) {
        NoxObject_semantic_search_result res =
          NoxSemantic_scope_resolve(
            node->data.unary.operation->data.token
          );

        if (res.had_fatal) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "propagation: operation token resolve returned false\n"
          );
  
          eval.eval.had_fatal = NOX_BOOL_TRUE;
          return eval;
        };

        if (!res.found) {
          if (!NoxSemantic_create_error(
            NOX_ERROR, NOX_ERROR_SEMANTIC,
            NULL,
            node->data.unary.operation->data.token->line,
            node->data.unary.operation->data.token->column,
            node->data.unary.operation->data.token->column +
              node->data.unary.operation->data.token->length,
            "use of undeclared identifier \"%.*s\"",
            (int)node->data.unary.operation->data.token->length,
            node->data.unary.operation->data.token->start
          )) {
            NOX_SEMANTIC_DEBUG_LOG(
              NOX_DEBUG_ERROR,
              "failure while creating undeclared identifier error\n"
            );

            eval.eval.had_fatal = NOX_BOOL_TRUE;
          }

          return eval;
        }

        if (res.symbol->declared_type != NOX_TYPE_BOOL) {
          NoxObject_error_note* note = NULL;

          if (res.symbol->declaration_token != NULL) {
            note = NoxError_create_note(
              "last assignment here:",
              res.symbol->declaration_token->line,
              res.symbol->declaration_token->column,
              0
            );

            if (note == NULL) {
              NOX_SEMANTIC_DEBUG_LOG(
                NOX_DEBUG_ERROR,
                "failure while creating error note 'last assignment here'\n"
              );
            }
          }

          if (!NoxSemantic_create_error(
            NOX_ERROR, NOX_ERROR_TYPE,
            note,
            node->data.unary.operation->data.token->line,
            node->data.unary.operation->data.token->column,
            node->data.unary.operation->data.token->column +
              node->data.unary.operation->data.token->length,
            "operator \"not\" requires a boolean operand, got %s",
            NoxDebug_value_type_name_lower(
              res.symbol->declared_type
            )
          )) {
            NOX_SEMANTIC_DEBUG_LOG(
              NOX_DEBUG_ERROR,
              "failure while creating type mismatch error\n"
            );

            eval.eval.had_fatal = NOX_BOOL_TRUE;
          }

          return eval;
        }
      }
    } break;


    case NOX_AST_OP_MINUS: {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_INFO,
        "operand: %s | operation type: %s | operation type inferred: %s\n",
        NoxDebug_show_ast_operator(node->data.unary.operand),
        NoxDebug_show_ast_type(node->data.unary.operation),
        NoxDebug_value_type_name_lower(operation_eval.type_inferred)
      );

      if (operation_eval.type != NOX_AST_IDENTIFIER) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "operation type != AST_IDENTIFIER\n"
        );

        eval.eval.had_fatal = NOX_BOOL_TRUE;
        return eval;
      }

      if (node->data.unary.operation->data.token == NULL) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "operation token = NULL\n"
        );

        eval.eval.had_fatal = NOX_BOOL_TRUE;
        return eval;
      }

      NoxObject_semantic_search_result res =
        NoxSemantic_scope_resolve(node->data.unary.operation->data.token);

      if (res.had_fatal) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "propagation: search returned fatal\n"
        );

        eval.eval.had_fatal = NOX_BOOL_TRUE;
        return eval;
      }

      if (!res.found) {
        if (!NoxSemantic_create_error(
          NOX_ERROR, NOX_ERROR_SEMANTIC,
          NULL,
          node->data.unary.operation->data.token->line,
          node->data.unary.operation->data.token->column,
          node->data.unary.operation->data.token->column +
            node->data.unary.operation->data.token->length,
          "use of undeclared identifier \"%.*s\"",
          (int)node->data.unary.operation->data.token->length,
          node->data.unary.operation->data.token->start
        )) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "failure while creating undeclared identifier error\n"
          );

          eval.eval.had_fatal = NOX_BOOL_TRUE;
        }

        return eval;
      }

      if (res.symbol->declared_type != NOX_TYPE_INT &&
          res.symbol->declared_type != NOX_TYPE_FLOAT) {
        NoxObject_error_note* note = NULL;

        if (res.symbol->declaration_token != NULL) {
          note = NoxError_create_note(
            "declared previously here:",
            res.symbol->declaration_token->line,
            res.symbol->declaration_token->column,
            0
          );

          if (note == NULL) {
            NOX_SEMANTIC_DEBUG_LOG(
              NOX_DEBUG_ERROR,
              "failure while creating error note 'declared previously here'\n"
            );
          }
        }

        if (!NoxSemantic_create_error(
          NOX_ERROR, NOX_ERROR_TYPE,
          note,
          node->data.unary.operation->data.token->line,
          node->data.unary.operation->data.token->column,
          node->data.unary.operation->data.token->column +
            node->data.unary.operation->data.token->length,
          "operator \"-\" cannot be applied to type %s",
          NoxDebug_value_type_name_lower(
            res.symbol->declared_type
          )
        )) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "failure while creating type mismatch error\n"
          );

          eval.eval.had_fatal = NOX_BOOL_TRUE;
        }

        return eval;
      }
    } break;


    default: {
      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "operand %s not recognised in unary\n",
        NoxDebug_show_ast_operator(node->data.unary.operand)
      );

      eval.eval.had_fatal = NOX_BOOL_TRUE;
    } break;
  }
  if (eval.eval.had_fatal) return eval;

  eval.type_inferred = NoxSemantic_get_type(node);
  eval.eval.result = operation_eval.eval.result;

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "type_inferred: %s\n",
    NoxDebug_value_type_name(eval.type_inferred)
  );

  return eval;
}
/* -------------------------------------- */


/* ---------- Binary Analysis ---------- */
NoxObject_semantic_visit_result
  NoxSemantic_analyze_binary
  (const NoxObject_AST_node* node) {

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "iniciado\n"
  );

  NoxObject_semantic_visit_result eval;
  memset(
    &eval.eval,
    0,
    sizeof(eval.eval)
  );

  /* Default to fatal; cleared once both operands are valid. */
  eval.eval.had_fatal = NOX_BOOL_TRUE;
  eval.type = NOX_AST_BINARY;
  eval.type_inferred = NOX_TYPE_INVALID;

  memset(
    &eval.data.binary,
    0,
    sizeof(eval.data.binary)
  );

  if (!NoxSemantic_self_evaluation(__func__, NOX_BOOL_TRUE))
  { return eval; }

  if (node == NULL) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node = NULL\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    // fatal = true
    // result = false
    return eval;
  }

  if (node->type != NOX_AST_BINARY) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "node->type != NOX_AST_BINARY\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    // fatal = true
    // result = false
    return eval;
  }

  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "left=%s | right=%s\n",
    node->data.binary.left == NULL ? "NULL" : "ok",
    node->data.binary.right == NULL ? "NULL" : "ok"
  );

  /* Visit both sides; AND/OR short-circuit is handled inside the visits. */
  const NoxObject_semantic_visit_result left_res =
    NoxSemantic_visit(node->data.binary.left);
  const NoxObject_semantic_visit_result right_res =
    NoxSemantic_visit(node->data.binary.right);

  if (left_res.eval.had_fatal || right_res.eval.had_fatal) {
    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    // fatal = true

    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: '%s' visit retornou fatal\n",
      left_res.eval.had_fatal && right_res.eval.had_fatal 
      ? "right' e 'left"
      : left_res.eval.had_fatal 
        ? "left" : "right"
    );

    return eval;
  }

  if (!left_res.eval.result || !right_res.eval.result) {
    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "visit de %s retornaram result false\n",
      !left_res.eval.result && !right_res.eval.result
      ? "left e right"
      : !left_res.eval.result
        ? "left" : "right"
    );

    // result = false
    eval.eval.had_fatal = NOX_BOOL_FALSE;
    return eval;
  }

  /* First tokens drive literal classification and diagnostic spans. */
  const NoxObject_token* left_token =
    NoxAST_get_first_token(node->data.binary.left);
  const NoxObject_token* right_token =
    NoxAST_get_first_token(node->data.binary.right);

  if (
    (
      node->data.binary.left == NULL ||
      left_token == NULL
    ) || (
      node->data.binary.right == NULL ||
      right_token == NULL
    )
  ) {
    if (node->data.binary.left == NULL ||
        left_token == NULL) {
      const char* null_msg = 
        node->data.binary.left == NULL
        ? "node" : "token";

      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "left %s = NULL\n",
        null_msg
      );

      eval.data.binary.left.had_fatal = NOX_BOOL_TRUE;
      // binary.left.result = false
    }
    else {
      const char* null_msg =
        node->data.binary.right == NULL
        ? "node" : "token";

      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "right %s = NULL\n",
        null_msg
      );

      eval.data.binary.right.had_fatal = NOX_BOOL_TRUE;
      // binary.right.result = false
    }

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    // fatal = true
    // result = false
    return eval;
  }

  eval.eval.had_fatal = NOX_BOOL_FALSE;

  eval.data.binary.left = left_res.eval;
  eval.data.binary.right = right_res.eval;

  const Nox_ASTOperator op = 
    node->data.binary.op;

  /* Comparison operators infer bool. */
  if (op == NOX_AST_OP_EQUAL ||
      op == NOX_AST_OP_NOT_EQUAL ||
      op == NOX_AST_OP_LESS ||
      op == NOX_AST_OP_LESS_EQUAL ||
      op == NOX_AST_OP_GREATER ||
      op == NOX_AST_OP_GREATER_EQUAL)
  { eval.type_inferred = NOX_TYPE_BOOL; }

  /* Null-null comparison warning (includes identifiers). */
  if (eval.type_inferred == NOX_TYPE_BOOL) {
    const Nox_ValueType left_type =
      NoxSemantic_get_type(node->data.binary.left);
    const Nox_ValueType right_type =
      NoxSemantic_get_type(node->data.binary.right);

    if (left_type == NOX_TYPE_NULL &&
        right_type == NOX_TYPE_NULL) {
      if (op == NOX_AST_OP_EQUAL || op == NOX_AST_OP_NOT_EQUAL) {
        if (!NoxSemantic_create_error(
          NOX_WARNING, NOX_ERROR_WARNING,
          NULL,
          left_token->line,
          left_token->column,
          right_token->column + right_token->length,
          "comparison between null and null always evaluates to %s",
          op == NOX_AST_OP_EQUAL ? "true" : "false"
        )) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_FATAL,
            "failed to create null-null comparison warning\n"
          );
          NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
          eval.eval.had_fatal = NOX_BOOL_TRUE;
          return eval;
        }
        eval.eval.result = NOX_BOOL_TRUE;
        return eval;
      }

      /* Ordering comparisons between two nulls. */
      const char* op_str = NoxDebug_show_ast_operator(op);
      if (!NoxSemantic_create_error(
        NOX_ERROR, NOX_ERROR_SEMANTIC,
        NULL,
        node->data.binary.op_token != NULL
          ? node->data.binary.op_token->line
          : left_token->line,
        node->data.binary.op_token != NULL
          ? node->data.binary.op_token->column
          : left_token->column,
        node->data.binary.op_token != NULL
          ? node->data.binary.op_token->column + node->data.binary.op_token->length
          : right_token->column + right_token->length,
        "cannot compare null with operator \"%s\"",
        op_str
      )) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "failed to create null ordering comparison error\n"
        );
        NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
      }
      eval.eval.had_fatal = NOX_BOOL_TRUE;
      return eval;
    }
  }

  /* Classify string/null literals for the comparison-specific paths. */
  Nox_BooleanType is_left_string_or_null_literal =
  (
    node->data.binary.left->type == NOX_AST_LITERAL &&
    (
      left_token->literal_type ==
        NOX_TOKEN_LIT_STRING ||
      left_token->literal_type ==
        NOX_TOKEN_LIT_NULL
    )
  ) ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

  Nox_BooleanType is_right_string_or_null_literal =
  (
    node->data.binary.right->type == NOX_AST_LITERAL &&
    (
      right_token->literal_type ==
        NOX_TOKEN_LIT_STRING ||
      right_token->literal_type ==
        NOX_TOKEN_LIT_NULL
    )
  ) ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

  /* Both sides are string/null literals. */
  if (is_left_string_or_null_literal &&
      is_right_string_or_null_literal) {
    eval.type_inferred = NOX_TYPE_BOOL;

    Nox_BooleanType is_left_string_literal =
      (left_token->literal_type ==
        NOX_TOKEN_LIT_STRING)
      ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

    Nox_BooleanType is_right_string_literal =
      (right_token->literal_type ==
        NOX_TOKEN_LIT_STRING)
      ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

    if (!is_left_string_literal &&
        !is_right_string_literal) {

      if (!NoxSemantic_create_error(
        NOX_WARNING, NOX_ERROR_WARNING,
        NULL,
        left_token->line,
        left_token->column, 
        right_token->column + right_token->length,
        "self-comparison always evaluates to %s; did you mean \"%s\"?",
        node->data.binary.op == NOX_AST_OP_EQUAL
        ? "true" : "false",
        node->data.binary.op == NOX_AST_OP_EQUAL
        ? "true" : "false"
      )) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "falha ao criar aviso 'self-comparison always evaluates to %s'\n",
          node->data.binary.op == NOX_AST_OP_EQUAL
          ? "true"
          : "false"
        );

        NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;

        // result = false
        eval.eval.had_fatal = NOX_BOOL_TRUE;
        return eval;
      }

      eval.eval.result = NOX_BOOL_TRUE;
      return eval;
    }

    else if (
      !(
        is_left_string_literal &&
        is_right_string_literal
      ) &&
      (
        is_left_string_literal || 
        is_right_string_literal
      )
    ) {
      const NoxObject_token* t =
        (is_left_string_literal)
        ? left_token : right_token;

      if (!NoxSemantic_create_error(
        NOX_WARNING, NOX_ERROR_WARNING,
        NULL,
        t->line,
        t->column, t->column + t->length,
        "comparison between literal string (\"%.*s\") and null always evaluates to false",
        (int)t->length, t->start
      )) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "falha ao criar aviso 'comparison between literal string (...) and null always evaluates to false'\n"
        );

        NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;

        // result = false
        eval.eval.had_fatal = NOX_BOOL_TRUE;

        return eval;
      }

      eval.eval.result = NOX_BOOL_TRUE;
      return eval;
    }

    // only strings
    if (op != NOX_AST_OP_EQUAL && op != NOX_AST_OP_NOT_EQUAL) {
      const Nox_ASTOperator op_structs[4] = {
        NOX_AST_OP_GREATER,
        NOX_AST_OP_GREATER_EQUAL,
        NOX_AST_OP_LESS,
        NOX_AST_OP_LESS_EQUAL
      };
      const char* op_strs[4] = {
        ">", ">=",
        "<", "<="
      };

      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "op_token=%s",
        (node->data.binary.op_token) == NULL ? "NULL" : "ok"
      );

      if (node->data.binary.op_token == NULL)
        { return eval; }

      NOX_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "","",
        " | start=%s | line=%zu | c_st=%zu | len=%zu",
        node->data.binary.op_token->start == NULL ? "NULL" : "ok",
        node->data.binary.op_token->line,
        node->data.binary.op_token->column,
        node->data.binary.op_token->length
      );

      NOX_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "", "", "\n"
      );

      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "operator=%s\n",
        NoxDebug_show_ast_operator(op)
      );

      for (int i = 0; i < 4; i++) {
        if (op_structs[i] == op) {
          if (!NoxSemantic_create_error(
            NOX_ERROR, NOX_ERROR_SEMANTIC,
            NULL,
            node->data.binary.op_token->line,
            node->data.binary.op_token->column,
            node->data.binary.op_token->column +
              node->data.binary.op_token->length,
            "operator \"%s\" cannot be used to compare strings",
            op_strs[i]
          )) {
            NOX_SEMANTIC_DEBUG_LOG(
              NOX_DEBUG_FATAL,
              "falha ao criar erro 'operator '%s' cannot be used to compare strings'\n",
              op_strs[i]
            );

            NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;

            // result = false
            eval.eval.had_fatal = NOX_BOOL_TRUE;
          }
          else {
            NOX_SEMANTIC_DEBUG_LOG(
              NOX_DEBUG_INFO,
              "erro 'operator '%s' cannot be used to compare strings' criado\n",
              op_strs[i]
            );
          }
          return eval;
        }
      }
    }

    return eval;
  }
  /* At least one side is a string/null literal in a comparison. */
  else if (
    (is_left_string_or_null_literal ||
    is_right_string_or_null_literal) &&
    eval.type_inferred == NOX_TYPE_BOOL
  ) {
    Nox_BooleanType is_left_value_null =
      NoxSemantic_get_type(node->data.binary.left)
      == NOX_TYPE_NULL
      ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

    Nox_BooleanType is_right_value_null =
      NoxSemantic_get_type(node->data.binary.right)
      == NOX_TYPE_NULL
      ? NOX_BOOL_TRUE : NOX_BOOL_FALSE;

    /* null == null / null != null. */
    if (
      (is_left_value_null && is_right_value_null) &&
      (node->data.binary.op == NOX_AST_OP_EQUAL ||
       node->data.binary.op == NOX_AST_OP_NOT_EQUAL)
      ) {
      if (!NoxSemantic_create_error(
        NOX_WARNING, NOX_ERROR_WARNING,
        NULL,
        left_token->line,
        left_token->column, 
        right_token->column + right_token->length,
        "self-comparison always evaluates to %s",
        node->data.binary.op == NOX_AST_OP_EQUAL
        ? "true"
        : "false"
      )) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "falha ao criar aviso 'self-comparison always evaluates to %s'\n",
          node->data.binary.op == NOX_AST_OP_EQUAL
          ? "true"
          : "false"
        );

        NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;

        eval.eval.had_fatal = NOX_BOOL_TRUE;
      }
    }
    /* Ordering comparisons between two nulls. */
    else if (is_left_value_null && is_right_value_null) {
      const Nox_ASTOperator op_structs[4] = {
        NOX_AST_OP_GREATER,
        NOX_AST_OP_GREATER_EQUAL,
        NOX_AST_OP_LESS,
        NOX_AST_OP_LESS_EQUAL
      };
      const char* op_strs[4] = {
        ">", ">=",
        "<", "<="
      };

      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "op_token=%s",
        (node->data.binary.op_token) == NULL ? "NULL" : "ok"
      );

      if (node->data.binary.op_token == NULL)
        { return eval; }

      NOX_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "","",
        " | start=%s | line=%zu | c_st=%zu | len=%zu",
        node->data.binary.op_token->start == NULL ? "NULL" : "ok",
        node->data.binary.op_token->line,
        node->data.binary.op_token->column,
        node->data.binary.op_token->length
      );

      NOX_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "", "", "\n"
      );

      NOX_SEMANTIC_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "operator=%s\n",
        NoxDebug_show_ast_operator(op)
      );

      for (int i = 0; i < 4; i++) {
        if (op_structs[i] == op) {
          if (!NoxSemantic_create_error(
            NOX_ERROR, NOX_ERROR_SEMANTIC,
            NULL,
            node->data.binary.op_token->line,
            node->data.binary.op_token->column,
            node->data.binary.op_token->column +
              node->data.binary.op_token->length,
            "cannot compare null with operator \"%s\"",
            op_strs[i]
          )) {
            NOX_SEMANTIC_DEBUG_LOG(
              NOX_DEBUG_FATAL,
              "falha ao criar erro \"cannot compare null with operator \"%s\"\"\n",
              op_strs[i]
            );

            NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;

            // result = false
            eval.eval.had_fatal = NOX_BOOL_TRUE;
            return eval;
          }
        }
      }
    }

    /* Remaining branch: string-vs-null warning. */
    else {
      const NoxObject_token* token =
        is_left_value_null
        ? right_token
        : left_token;

      NoxObject_error_note* note = NULL;

      if (token->type == NOX_TOKEN_IDENTIFIER) {
        NoxObject_semantic_search_result sr =
          NoxSemantic_scope_resolve(token);

        if (sr.had_fatal) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_FATAL,
            "propagation: fatal retornado de 'scope_resolve'\n"
          );

          eval.eval.had_fatal = NOX_BOOL_TRUE;
          return eval;
        }

        if (!sr.found) {
          if (!NoxSemantic_create_error(
            NOX_ERROR, NOX_ERROR_SEMANTIC,
            NULL,
            token->line,
            token->column,
            token->column + token->length,
            "use of undeclared identifier \"%.*s\"",
            (int)token->length, token->start
          )) {
            NOX_SEMANTIC_DEBUG_LOG(
              NOX_DEBUG_FATAL,
              "falha ao criar erro \
              'use of undeclared identifier '%.*s'\n",
              (int)token->length, token->start
            );

            NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;

            // result = false
            eval.eval.had_fatal = NOX_BOOL_TRUE;
          }

          return eval;
        }

        note = NoxError_create_note(
          "declared before here:",
          sr.symbol->declaration_token->line,
          sr.symbol->declaration_token->column,
          sr.symbol->declaration_token->column + 
            sr.symbol->declaration_token->length
        );

        if (note == NULL) {
          NOX_SEMANTIC_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "falha ao criar nota 'declared before here'\n"
          );
        }
      }

      if (!NoxSemantic_create_error(
        NOX_WARNING, NOX_ERROR_WARNING,
        note,
        token->line, token->column,
        token->column + token->length,
        "self-comparison always evaluates to %s; did you mean %s?",
        node->data.binary.op == NOX_AST_OP_EQUAL ? "true" : "false",
        node->data.binary.op == NOX_AST_OP_EQUAL ? "true" : "false"
      )) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "falha ao criar erro \
          'self-comparison always evaluates to %s; did you mean %s?'",
          node->data.binary.op == NOX_AST_OP_EQUAL ? "true" : "false",
          node->data.binary.op == NOX_AST_OP_EQUAL ? "true" : "false"
        );

        NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;

        // result = false
        eval.eval.had_fatal = NOX_BOOL_TRUE;

        return eval;
      }
    }

    eval.eval.result = NOX_BOOL_TRUE;
    return eval;
  }

  /* Arithmetic requires numeric operands and infers int/float. */
  if (op == NOX_AST_OP_PLUS ||
      op == NOX_AST_OP_MINUS ||
      op == NOX_AST_OP_MULTIPLY ||
      op == NOX_AST_OP_DIVIDE ||
      op == NOX_AST_OP_MODULE) {
    const Nox_ValueType left_type =
      NoxSemantic_get_type(node->data.binary.left);
    const Nox_ValueType right_type =
      NoxSemantic_get_type(node->data.binary.right);

    if (!NoxSemantic_type_is_number(left_type) ||
        !NoxSemantic_type_is_number(right_type)) {
      const NoxObject_token* err_token =
        node->data.binary.op_token != NULL
        ? node->data.binary.op_token
        : left_token;

      if (!NoxSemantic_create_error(
        NOX_ERROR, NOX_ERROR_TYPE,
        NULL,
        err_token->line,
        err_token->column,
        err_token->column + err_token->length,
        "operator \"%.*s\" cannot be applied to %s and %s",
        (int)err_token->length, err_token->start,
        NoxDebug_value_type_name_lower(left_type),
        NoxDebug_value_type_name_lower(right_type)
      )) {
        NOX_SEMANTIC_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "falha ao criar erro de tipo aritmético\n"
        );
        NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
      }

      // result = false
      eval.eval.had_fatal = NOX_BOOL_TRUE;
      return eval;
    }

    /* Modulo always yields int; other ops follow float promotion. */
    eval.type_inferred =
       (left_type != NOX_TYPE_FLOAT &&
        right_type != NOX_TYPE_FLOAT)
      ? NOX_TYPE_INT
      : NOX_TYPE_FLOAT;
  }

  /* No fatal error: report success. */
  eval.eval.result = NOX_BOOL_TRUE;
  eval.data.binary.left.result = NOX_BOOL_TRUE;
  eval.data.binary.right.result = NOX_BOOL_TRUE;
  eval.data.binary.op = NOX_BOOL_TRUE;
  return eval;
}
/* ------------------------------------- */