#include "parser_aux.h"

#include "../structures/structures.h"
#include "../structures/ast_structures.h"

#include "../aux_files/globals.h"

#include "parser_flow.h"

#include "parser_block.h"
#include "parser_cond.h"

/*=========================================
====             CONDITION             ====
=========================================*/
NoxObject_AST_node* NoxParser_parse_condition
  (NoxObject_parser_info* p) {
  if (!NoxParser_is_info_valid(p))
    { return NULL; }

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_condition",
    "iniciado\n"
  );

  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
    "PARSER",
    "parse_condition",
    "token atual: %s\n",
    NoxDebug_show_token(NoxParser_peek(p, 0))
  );
  if (!NoxParser_match(p, NOX_IF, 0)) 
    { return NULL; }

  NoxObject_token* if_token =
    NoxParser_peek(p, 0);

  NoxParser_advance(p, 0); // consome 'if'

  // Verifica se a condição está ausente
  const NoxObject_token* start =
    NoxParser_peek(p, 0);

  if (
    start != NULL &&
    (
      start->type == NOX_LBRACE ||
      start->type == NOX_EOF_TOKEN ||
      start->type == NOX_NEW_LINE
    )
  ) {
    NoxError_free(
    NoxParser_create_error(
        p, NULL,
        NOX_ERROR,
        NOX_ERROR_SYNTAX,
        start->line,
        start->column,
        start->column + start->length,
        "expected expression after \"if\""
      )
    );

    return NULL;
  }

  // ---- CONDITION ----
  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_condition",
    "obtendo condição\n"
  );
  NoxObject_AST_node* condition =
    NoxParser_parse_logical_or(p);
  if (condition == NULL) {
    NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
      "PARSER",
      "parse_condition",
      "não foi possível obter condição\n"
    );

    return NULL;
  }
  else {
    NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
      "PARSER",
      "parse_condition",
      "condição obtida: %s | token=%s | if_token=%s\n",
      NoxDebug_show_ast_type(condition),
      NoxDebug_show_token(NoxAST_get_first_token(condition)),
      NoxDebug_show_token(if_token)
    );
  }

  // ---- ---- (condition)
  // Skip every consecutive newline before the 'then' block.
  while (NoxParser_match(p, NOX_NEW_LINE, 0))
    { NoxParser_advance(p, 0); }
  // ---


  // ---- THEN ----
  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_condition",
    "criando bloco 'then'\n"
  );
  NoxObject_dynamic_array* then_block = 
    NoxParser_parse_block(p);

  if (then_block == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_condition",
      "bloco 'then' = NULL\n"
    );

    // 'parse_block' already created a error 'expected {'
    NoxParser_ast_free(condition);
    return NULL;
  }

  // ---- ---- (then)

  // Pula linhas
  while (NoxParser_match(p, NOX_NEW_LINE, 0))
    { NoxParser_advance(p, 0); }
  // ---

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_condition",
    "existe bloco 'else': %s\n",
    NoxParser_match(p, NOX_ELSE, 0) ? "true" : "false"
  );

  // ---- ELSE ----
  NoxObject_token* else_token = NULL;

  NoxObject_dynamic_array* else_block = NULL;
  if (NoxParser_match(p, NOX_ELSE, 0)) {
    else_token = NoxParser_peek(p, 0);
    NoxParser_advance(p, 0); // Consome 'else'
    NOX_DEBUG_LOG(NOX_DEBUG_INFO,
      "PARSER",
      "parse_condition",
      "coletando bloco 'else'\n"
    );

    if (NoxParser_match(p, NOX_IF, 0)) {
      // 'else if [...] {...}'
      NoxObject_AST_node* nested =
        NoxParser_parse_condition(p);
      if (nested == NULL) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "PARSER",
          "parse_condition",
          "nested = NULL\n"
        );

        NoxParser_ast_free(condition);
        NoxDynaArr_free(else_block);
        NoxDynaArr_free(then_block);
        return NULL;
      }

      else_block = NoxDynaArr_create(
        sizeof(NoxObject_AST_node*),
        NoxParser_ast_copier,
        NoxParser_ast_destructor,
        NULL
      );

      if (
        else_block == NULL ||
        !NoxDynaArr_push(else_block, &nested, sizeof(NoxObject_AST_node*))
      ) {
        // Internal failure: no user-facing syntax error here.
        NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "PARSER",
          "parse_condition",
          "falha interna ao montar bloco 'else if'\n"
        );
        NoxDynaArr_free(else_block);
        NoxParser_ast_free(nested);
        NoxParser_ast_free(condition);
        NoxDynaArr_free(then_block);
        return NULL;
      }
      NoxParser_ast_free(nested); // array já fez deep-copy
    }

    else {
      else_block = NoxParser_parse_block(p);
    }

    if (else_block == NULL) {
      NOX_DEBUG_LOG(NOX_DEBUG_INFO,
        "PARSER",
        "parse_condition",
        "bloco 'else' vazio\n"
      );
    }
  }

  // ---- ---- (else)

  // Monta nó NOX_AST_IF
  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_condition",
    "criando nó NOX_AST_IF\n"
  );
  NoxObject_AST_node* node = (NoxObject_AST_node*)
    NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));
  if (node == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_condition",
      "não foi possível criar nó\n"
    );
    NoxParser_ast_free(condition);
    NoxDynaArr_free(then_block);
    if (else_block) NoxDynaArr_free(else_block);
    return NULL;
  }

  node->type = NOX_AST_IF;

  // tokens
  node->data.if_statement.if_token = if_token;
  node->data.if_statement.else_token = else_token;

  // condition
  node->data.if_statement.condition   = condition;

  // branchs
  node->data.if_statement.then_branch = then_block;
  node->data.if_statement.else_branch = else_block; // pode ser NULL

  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
    "PARSER",
    "parse_condition",
    "no=%s | cond=%s | then=%zu stmt(s) | else=%s (%zu stmt(s)) | if=%s | else_token=%s\n",
    NoxDebug_show_ast_type(node),
    NoxDebug_show_ast_type(condition),
    then_block->count,
    (else_block != NULL) ? "presente" : "ausente",
    (else_block != NULL) ? else_block->count : 0,
    NoxDebug_show_token(if_token),
    NoxDebug_show_token(else_token)
  );

  return node;
}

/*=========================================
====               WHILE               ====
=========================================*/
NoxObject_AST_node* NoxParser_parse_while
  (NoxObject_parser_info* p) {
  if (!NoxParser_is_info_valid(p))
    { return NULL;}

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_while",
    "iniciado\n"
  );

  if (!NoxParser_match(p, NOX_WHILE, 0)) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_while",
      "token atual não é 'while'\n"
    );

    return NULL;
  }

  NoxObject_token* while_token =
    NoxParser_peek(p, 0);
  NoxParser_advance(p, 1); // Consome 'while'

  // Pula linha
  while (NoxParser_match(p, NOX_NEW_LINE, 0))
    { NoxParser_advance(p, 1); }
  // ----

  if (
      NoxParser_match(p, NOX_LBRACE, 0) ||
      NoxParser_match(p, NOX_EOF_TOKEN, 0) ||
      NoxParser_match(p, NOX_NEW_LINE, 0)
    ) {
    NoxError_free(
    NoxParser_create_error(
        p, NULL,
        NOX_ERROR,
        NOX_ERROR_SYNTAX,
        while_token->line,
        while_token->column,
        while_token->column + while_token->length,
        "expected expression after \"while\""
      )
    );
    return NULL;
  }

  NoxObject_AST_node* condition =
    NoxParser_parse_logical_or(p);
  if (condition == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_while",
      "condition = NULL\n"
    );
    return NULL;
  }

  // Pula linha
  while (NoxParser_match(p, NOX_NEW_LINE, 0))
    { NoxParser_advance(p, 1); }
  // ----

  p->loop_depth++;
  NoxObject_dynamic_array* body =
    NoxParser_parse_block(p);
  p->loop_depth--;

  if (body == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_while",
      "body = NULL\n"
    );
    NoxParser_ast_free(condition);
    return NULL;
  }

  NoxObject_AST_node* node = (NoxObject_AST_node*)
    NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));
  if (node == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_while",
      "failed to allocate main node\n"
    );

    NoxParser_ast_free(condition);
    NoxDynaArr_free(body);
    return NULL;
  }

  node->type = NOX_AST_WHILE;

  node->data.while_statement.while_token = while_token;
  node->data.while_statement.body = body;
  node->data.while_statement.condition = condition;

  return node;
}