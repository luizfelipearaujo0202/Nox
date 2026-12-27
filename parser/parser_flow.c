#include <stddef.h>

#include "../structures/structures.h"
#include "../structures/ast_structures.h"

#include "../aux_files/globals.h"
#include "../aux_files/dynamic_array.h"

#include "parser_aux.h"

#include "parser_flow.h"

#include "parser_block.h"
#include "parser_cond.h"
#include "parser_control.h"
#include "parser_assign.h"

/*========================================
====               JUMP               ====
========================================*/
NoxObject_AST_node* NoxParser_parse_jump
  (NoxObject_parser_info* p) {
  if (!NoxParser_is_info_valid(p))
    { return NULL;}

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_jump",
    "iniciado\n"
  );

  NoxObject_token* t =
    NoxParser_peek(p, 0);

  // consome 'break' / 'continue'
  NoxParser_advance(p, 1); 

  if (p->loop_depth == 0) {
    NoxError_free(
      NoxParser_create_error(
        p, NULL,
        NOX_ERROR,
        NOX_ERROR_SYNTAX,
        t->line,
        t->column,
        t->column + t->length,
        "\"%s\" outside loop",
        t->type == NOX_TOKEN_BREAK ? "break" : "continue"
      )
    );
    return NULL;
  }

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_jump",
    "criando nó\n"
  );
  NoxObject_AST_node* node = (NoxObject_AST_node*)
    NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));
  if (node == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_jump",
      "não foi possível criar nó\n"
    );
    return NULL;
  }

  node->type = (t->type == NOX_TOKEN_BREAK) 
    ? NOX_AST_BREAK 
    : NOX_AST_CONTINUE;

  node->data.token = t;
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

  if (!NoxParser_match(p, NOX_TOKEN_WHILE, 0)) {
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

  NoxParser_jump_newlines(p);

  if (
      NoxParser_match(p, NOX_TOKEN_LBRACE, 0) ||
      NoxParser_match(p, NOX_TOKEN_EOF, 0) ||
      NoxParser_match(p, NOX_TOKEN_NEW_LINE, 0)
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

  NoxParser_jump_newlines(p);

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


/*=========================================
====                FOR                ====
=========================================*/
NoxObject_AST_node* NoxParser_parse_for
  (NoxObject_parser_info* p) {
  if (!NoxParser_is_info_valid(p))
    { return NULL;}

  NOX_PARSER_DEBUG_LOG(
    NOX_DEBUG_INFO, "started\n"
  );

  if (!NoxParser_match(p, NOX_TOKEN_FOR, 0)) {
    NOX_PARSER_DEBUG_LOG(
      NOX_DEBUG_FATAL, 
      "token != FOR\n"
    );

    return NULL;
  }

  /* --- --- (token) */
  NoxObject_token* for_token = NoxParser_peek(p, 0);

  if (for_token == NULL) {
    NOX_PARSER_DEBUG_LOG(
      NOX_DEBUG_FATAL, 
      "for_token = NULL\n"
    );

    return NULL;
  }

  NoxParser_advance(p, 1); // Consumes 'for'
  NoxParser_jump_newlines(p);

  if (
      NoxParser_match(p, NOX_TOKEN_LBRACE, 0) ||
      NoxParser_match(p, NOX_TOKEN_EOF, 0) ||
      NoxParser_match(p, NOX_TOKEN_NEW_LINE, 0)
    ) {
    NoxError_free(
    NoxParser_create_error(
        p, NULL,
        NOX_ERROR,
        NOX_ERROR_SYNTAX,
        for_token->line,
        for_token->column,
        for_token->column + for_token->length,
        "expected expression after \"for\""
      )
    );
    return NULL;
  }

  /* --- --- (init) */
  if (!NoxParser_match(p, NOX_TOKEN_SEMICOLON, 0) &&
      !NoxParser_match(p, NOX_TOKEN_IDENTIFIER, 0) &&
      (!NoxParser_match(p, NOX_TOKEN_PIPE, 1) &&
       !NoxParser_match(p, NOX_TOKEN_ASSIGN, 1))) {
    NoxError_free(
      NoxParser_create_error(
        p, NULL,
        NOX_ERROR,
        NOX_ERROR_SYNTAX,
        for_token->line,
        for_token->column,
        0,
        "invalid initialization in 'for' statement"
      )
    );

    return NULL;
  }

  /* Init can be NULL: for ;<cond>;<increment> {...} */
  NoxObject_AST_node* init = NULL;
  if (!NoxParser_match(p, NOX_TOKEN_SEMICOLON, 0)) {
    init = NoxParser_parse_assignment(p);

    if (init == NULL) {
      { NoxParser_ast_free(init); return NULL; }
    }
  }

  if (!NoxParser_match(p, NOX_TOKEN_NEW_LINE, 0)) {
    if (!NoxParser_expect(
        p, NOX_TOKEN_SEMICOLON,
        "expected \";\" after initialization in for statement"
      )) { NoxParser_ast_free(init); return NULL; }
  }


  NoxParser_advance(p, 1); // consumes ';'
  NoxParser_jump_newlines(p);

  /* --- --- (condition) */
  /* Condition can be NULL: for <init>;;>increment> {...} */
  NoxObject_AST_node* cond = NULL;
  if (!NoxParser_match(p, NOX_TOKEN_SEMICOLON, 0)) {
    cond = NoxParser_parse_logical_or(p);

    if (cond == NULL)
      { NoxParser_ast_free(init); return NULL; }
  }

  if (!NoxParser_match(p, NOX_TOKEN_NEW_LINE, 0)) {
    if (!NoxParser_expect(
        p, NOX_TOKEN_SEMICOLON,
        "expected \";\" after condition in for statement"
      )) {
      NoxParser_ast_free(init);
      NoxParser_ast_free(cond);
      return NULL;
    }
  }

  NoxParser_advance(p, 1); // consumes ';'
  NoxParser_jump_newlines(p);

  /* --- --- (increment) */
  /* Increment can be NULL: for <init>;<condition>; {...} */
  NoxObject_AST_node* inc = NULL;

  if (
      !NoxParser_match(p, NOX_TOKEN_LBRACE, 0) &&
      !NoxParser_match(p, NOX_TOKEN_EOF, 0) &&
      !NoxParser_match(p, NOX_TOKEN_NEW_LINE, 0)
    ) {
    if (
      (
        NoxParser_match(p, NOX_TOKEN_IDENTIFIER, 0) &&
        (NoxParser_match(p, NOX_TOKEN_INCREMENT, 1) ||
         NoxParser_match(p, NOX_TOKEN_DECREMENT, 1))
      )
      ||
      (
        (NoxParser_match(p, NOX_TOKEN_INCREMENT, 0) ||
         NoxParser_match(p, NOX_TOKEN_DECREMENT, 0)) &&
        NoxParser_match(p, NOX_TOKEN_IDENTIFIER, 1)
      )
    ) { inc = NoxParser_parse_incdec(p); }

    else inc = NoxParser_parse_assignment(p);

    if (inc == NULL) {
      NoxParser_ast_free(init);
      NoxParser_ast_free(cond);
      return NULL;
    }
  }

  NoxParser_jump_newlines(p);

  // unnecessary use of semicolon
  if (NoxParser_match(p, NOX_TOKEN_SEMICOLON, 0)) {
    const NoxObject_token* t =
      NoxParser_peek(p, 0); // ';'

    NoxError_free(
      NoxParser_create_error(
        p, NULL,
        NOX_WARNING,
        NOX_ERROR_WARNING,
        t->line, t->column,
        t->column + t->length,
        "unnecessary semicolon after expression; remove it instead"
      )
    );

    NoxParser_advance(p, 1); // consumes unnecessary ';'
  }

  NoxParser_jump_newlines(p);

  // --- --- (body)
  p->loop_depth++;
  NoxObject_dynamic_array* body = NoxParser_parse_block(p);
  p->loop_depth--;

  if (body == NULL) {
    NOX_PARSER_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "body = NULL\n"
    );

    NoxParser_ast_free(init);
    NoxParser_ast_free(cond);
    NoxParser_ast_free(inc);

    return NULL;
  }


  NoxObject_AST_node* node = 
    (NoxObject_AST_node*)
    NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));

  if (node == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_while",
      "failed to allocate main node\n"
    );

    NoxParser_ast_free(init);
    NoxParser_ast_free(cond);
    NoxParser_ast_free(inc);

    return NULL;
  }

  node->type = NOX_AST_FOR;

  node->data.for_statement.for_token = for_token;

  node->data.for_statement.init = init;
  node->data.for_statement.condition = cond;
  node->data.for_statement.increment = inc;

  node->data.for_statement.body = body;

  return node;
}