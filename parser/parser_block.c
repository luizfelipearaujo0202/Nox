#include "../structures/structures.h"
#include "../structures/ast_structures.h"

#include "../aux_files/globals.h"

#include "parser_expr.h"
#include "parser_cond.h"
#include "parser_block.h"
#include "parser_assign.h"
#include "parser_control.h"
#include "parser_flow.h"

/*=========================================
====               BLOCK               ====
=========================================*/
NoxObject_dynamic_array* NoxParser_parse_block
  (NoxObject_parser_info* p) {
  if (!NoxParser_is_info_valid(p))
    { return NULL; }

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_block",
    "iniciado\n"
  );

  // Blocos são iniciados por '{'
  if (!NoxParser_expect(p, NOX_TOKEN_LBRACE, "expected \"{\""))
  { return NULL; }

  const NoxObject_token* opened_brace =
    NoxParser_peek(p, 0);
  NoxParser_advance(p, 1); // Consome '{'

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
        "unnecessary semicolon after block opening; use newline instead"
      )
    );
  }

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_block",
    "criando nota 'opened here' para erros\n"
  );
  
  NoxObject_error_note* note = 
    NoxError_create_note(
      "opened here:",
      opened_brace->line,
      opened_brace->column,
      opened_brace->column +
        opened_brace->length
    );

  if (note == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_block",
      "erro ao criar nota\n"
    );
    // A nota vazia não impede a criação do erro,
    // por isso não tem return nesse escopo.
  }

  /*
   * A posse da nota passa para create_error quando ela é repassada
   * (erros de bloco não fechado). Nos outros returns, quem libera é
   * este parse_block, via destructor(&note).
   */

  // Criação do array de nodes para o bloco
  NoxObject_dynamic_array* arr =
    NoxDynaArr_create(
      sizeof(NoxObject_AST_node*),
      NoxParser_ast_copier,
      NoxParser_ast_destructor,
      NULL
    );

  if (arr == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_block",
      "falha ao criar array de nodes\n"
    );

    NoxError_note_destructor(&note);
    return NULL;
  }

  while (!NoxParser_match(p, NOX_TOKEN_RBRACE, 0)) {
    NoxObject_AST_node* stmt = NULL;
    if (NoxParser_match(p, NOX_TOKEN_EOF, 0)) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "PARSER",
        "parse_block",
        "bloco não fechado | pos=%zu\n",
        p->pos
      );

      const NoxObject_token* t =
        NoxParser_peek(p, 0);
      
      NoxError_free(
      NoxParser_create_error(
          p, note,
          NOX_ERROR,
          NOX_ERROR_SYNTAX,
          t->line,
          t->column,
          t->column + t->length,
          "expected \"}\""
        )
      );

      // Libera array
      NoxDynaArr_free(arr);
      return NULL;
    }

    while (
      NoxParser_match(p, NOX_TOKEN_NEW_LINE, 0) ||
      NoxParser_match(p, NOX_TOKEN_SEMICOLON, 0)
    ) { NoxParser_advance(p, 1); }

    // '}' fechando bloco -> para loop
    if (NoxParser_match(p, NOX_TOKEN_RBRACE, 0)) { 
        if (NoxParser_match(p, NOX_TOKEN_SEMICOLON, 1)) {
          const NoxObject_token* t =
            NoxParser_peek(p,1);

          NoxError_free(
            NoxParser_create_error(
              p, NULL,
              NOX_WARNING,
              NOX_ERROR_WARNING,
              t->line,
              t->column,
              t->column + t->length,
              "unnecessary semicolon after block closure; use newline instead"
            )
          );
        }

        break; 
      }

    if (
      NoxParser_match(p, NOX_TOKEN_CONTINUE, 0) ||
      NoxParser_match(p, NOX_TOKEN_BREAK, 0)
    ) { stmt = NoxParser_parse_jump(p); }

    else if (NoxParser_match(p, NOX_TOKEN_LBRACE, 0))
      { stmt = NoxParser_parse_block_node(p); }

    else if (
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
    ) { stmt = NoxParser_parse_incdec(p); }

    // token 'else' -> fecha bloco à força e dá erro
    else if (NoxParser_match(p, NOX_TOKEN_ELSE, 0)) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "PARSER",
        "parse_block",
        "bloco não fechado | pos=%zu\n",
        p->pos
      );

      const NoxObject_token* t =
        NoxParser_peek(p, 0);
      
      NoxError_free(
      NoxParser_create_error(
          p, note,
          NOX_ERROR,
          NOX_ERROR_SYNTAX,
          t->line,
          t->column,
          t->column + t->length,
          "expected \"}\""
        )
      );
      NoxDynaArr_free(arr);
      NoxParser_skip_unclosed_block(p);
      return NULL;
    }



    else if (
      NoxParser_match(p, NOX_TOKEN_DECL, 0) &&
      (
        NoxParser_match(p, NOX_TOKEN_CONST_MOD, 1) ||
        NoxParser_match(p, NOX_TOKEN_IDENTIFIER, 1)
      )
    ) {
      stmt = NoxParser_parse_decl(p);
    }



    else if (
      NoxParser_match(p, NOX_TOKEN_IDENTIFIER, 0) &&
      (
        NoxParser_match(p, NOX_TOKEN_ASSIGN, 1) ||
        NoxParser_is_assign_operator(
          NoxParser_peek(p, 1),
          0, 1, 1, 1, 1, 1
        ) ||
        NoxParser_match(p, NOX_TOKEN_PIPE, 1)
      )
    ) {
      stmt = NoxParser_parse_assignment(p);
    }

    else if (NoxParser_match(p, NOX_TOKEN_LITERAL, 0))
    { 
      if (
          NoxParser_peek(p, 0)->literal_type == 
            NOX_TOKEN_LIT_INT 
        ||
          NoxParser_peek(p, 0)->literal_type ==
            NOX_TOKEN_LIT_FLOAT
        ) {
        NOX_DEBUG_LOG(NOX_DEBUG_INFO,
          "PARSER",
          "parse_block",
          "iniciando 'parse_expression'\n"
        );
        stmt = NoxParser_parse_expression(p);
      }

      // Null is handled as a plain literal, like strings and booleans.
      else if (
        NoxParser_peek(p, 0)->literal_type ==
          NOX_TOKEN_LIT_STRING
        ||
        NoxParser_peek(p, 0)->literal_type ==
          NOX_TOKEN_LIT_TRUE
        ||
        NoxParser_peek(p, 0)->literal_type ==
          NOX_TOKEN_LIT_FALSE
        ||
        NoxParser_peek(p, 0)->literal_type ==
          NOX_TOKEN_LIT_NULL
      ) {
        NOX_DEBUG_LOG(NOX_DEBUG_INFO,
          "PARSER",
          "parse_block",
          "criando node literal\n"
        );

        stmt = (NoxObject_AST_node*)
          NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));

        if (stmt == NULL) {
          NOX_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "PARSER",
            "parse_block",
            "falha ao alocar node\n"
          );

          NoxError_note_destructor(&note);
          NoxDynaArr_free(arr);
          return NULL;
        }

        stmt->type = NOX_AST_LITERAL;
        stmt->data.token = NoxParser_peek(p, 0);
        NoxParser_advance(p, 1);
      }
    }

    else if (NoxParser_match(p, NOX_TOKEN_IF, 0)) {
      NOX_DEBUG_LOG(NOX_DEBUG_INFO,
        "PARSER",
        "parse_block",
        "iniciando 'parse_if'\n"
      );

      stmt = NoxParser_parse_if(p); 
    }

    else {
      NOX_DEBUG_LOG(NOX_DEBUG_INFO,
        "PARSER",
        "parse_block",
        "iniciando 'parse_logical_or'\n"
      );
      stmt = NoxParser_parse_logical_or(p); 
    }

    if (stmt == NULL) {
      NoxError_note_destructor(&note);
      NoxDynaArr_free(arr);
      return NULL;
    }

    if (!NoxDynaArr_push(arr, &stmt, sizeof(NoxObject_AST_node*))) {
      NoxParser_ast_free(stmt);
      NoxError_note_destructor(&note);
      NoxDynaArr_free(arr);
      return NULL;
    }

    /* array copiou; libera o original */
    NoxParser_ast_free(stmt);
  }

  NoxParser_advance(p, 1); // consome '}'
  NoxError_note_destructor(&note);
  return arr;
}

/*========================================
====            BLOCK NODE            ====
========================================*/
NoxObject_AST_node* NoxParser_parse_block_node
  (NoxObject_parser_info* p) {
  if (!NoxParser_is_info_valid(p))
    { return NULL; }

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_block_node",
    "iniciado\n"
  );

  if (!NoxParser_match(p, NOX_TOKEN_LBRACE, 0)) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_block_node",
      "token atual não é '{'\n"
    );
    return NULL;
  }

  NoxObject_token* token =
    NoxParser_peek(p, 0);

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_block_node",
    "processando statements\n"
  );
  NoxObject_dynamic_array* stmts =
    NoxParser_parse_block(p);

  if (stmts == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_block_node",
      "erro enquanto processava statements\n"
    );

    return NULL;
  }

  NoxObject_AST_node* node = (NoxObject_AST_node*)
    NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));

  if (node == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_block_node",
      "falha ao alocar node\n"
    );

    NoxDynaArr_free(stmts);
    return NULL;
  }

  node->type = NOX_AST_BLOCK;
  node->data.block.brace_token = token;
  node->data.block.statements = stmts;
  return node;
}

/*========================================
====               SKIP               ====
========================================*/
void NoxParser_skip_unclosed_block
  (NoxObject_parser_info* p) {
  if (!NoxParser_is_info_valid(p))
    { return; }

  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "PARSER",
    "skip_unclosed_block",
    "iniciado"
  );

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "skip_unclosed_block",
    " | pos=%zu",
    p->pos
  );

  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE | NOX_DEBUG_INFO,
    "", "",
    "\n"
  );

  while (
    !NoxParser_match(p, NOX_TOKEN_RBRACE, 0) &&
    !NoxParser_match(p, NOX_TOKEN_EOF, 0)
  ) { NoxParser_advance(p, 0); }

  if (NoxParser_match(p, NOX_TOKEN_RBRACE, 0))
    { NoxParser_advance(p, 0); }

  /*
  Para no Nox_NEW_LINE de propósito: o sync do parse_program
  reconhece ele e não engole a próxima instrução.
  */
}