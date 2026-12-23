#pragma once

// parser.h

#include "../parser/parser_aux.h"
#include "../parser/parser_cond.h"
#include "../parser/parser_expr.h"
#include "../parser/parser_assign.h"

#include "../structures/ast_structures.h"
#include "../structures/structures.h"

#include "../error/error_registry.h"
#include "error.h"

#include "../aux_files/debug.h"
#include "../aux_files/globals.h"
#include "../var/var.h"

#include <stddef.h>
#include <stdio.h>

/*
=======================
====    PARSING    ====
=======================
*/

// Forward declarations
static inline NoxObject_AST_node*
  NoxParser_parse_logical_or
    (NoxObject_parser_info* p);

static inline NoxObject_AST_node*
  NoxParser_parse_condition(
    NoxObject_parser_info* p
  );
// -----

/*
- Função: NoxParser_parse_primary_ex

- Parâmetros:
  @p        - Informações do parser
  @expected - Rótulo do que deveria vir (normalmente
              "expression"). Quando informado, a
              mensagem muda de "unexpected token"
              para "expected <expected>".

- Objetivo:
Versão parametrizada de NoxParser_parse_primary:
monta o nó folha (literal, identificador, if, while
ou expressão entre parênteses) e permite ao chamador
definir o texto do erro de token inesperado.

- Retorno:
  * Ponteiro para o nó AST (NoxObject_AST_node*)
  ! NULL

- Notas:
  * @expected == NULL mantém a mensagem genérica.
  * Nox_NEW_LINE/EOF não têm largura visível: quando há
    contexto, o erro é ancorado no token anterior.
*/
static inline NoxObject_AST_node*
  NoxParser_parse_primary_ex(
    NoxObject_parser_info* p,
    const char* expected
  ) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_TRACE,
      "PARSER",
      "parse_primary",
      "iniciado\n"
    );
    
    if (!NoxParser_is_info_valid(p))
      { NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "PARSER",
          "parse_primary",
          "NoxObject_parser_info (p) inválido\n"
        );
        return NULL; }

    NOX_DEBUG_LOG(NOX_DEBUG_INFO,
      "PARSER",
      "parse_primary",
      "p: %s | p->tokens: %s\n",
      p ? "OK" : "NULL", p && p->tokens ? "OK" : "NULL"
    );

    Nox_BooleanType error_ok =
      NOX_BOOL_TRUE;

    if (p->errors == NULL || 
        p->errors->registry == NULL)
      { error_ok = NOX_BOOL_FALSE; }

    NoxObject_token* current = NoxParser_peek(p, 0);

    NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
      "PARSER",
      "parse_primary",
      "current=%s | token=%s | literal=%s | expected='%s'\n",
      current ? "OK" : "NULL",
      NoxDebug_show_token(current),
      NoxDebug_show_token_type(current),
      (expected != NULL) ? expected : "-"
    );
    if (current == NULL) 
      { return NULL; }

    NoxObject_AST_node* node = (NoxObject_AST_node*)\
        NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));

    if (node == NULL) 
      { NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "PARSER",
          "parse_primary",
          "erro ao alocar 'node'\n"
        );
        return NULL; }

    NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
      "PARSER",
      "parse_primary",
      "token atual: %s | pos: %zu\n",
      NoxDebug_show_token(current), 
      p->pos
    );

    if (current->type == NOX_LITERAL) {
      // literal value
      node->type = NOX_AST_LITERAL;
    }
    else if (current->type == NOX_IDENTIFIER) {
      // variable
      node->type = NOX_AST_IDENTIFIER;
    }
    else if (current->type == NOX_IF) {
      // condition
      NOX_MEM_FREE(node);
      node = NoxParser_parse_condition(p);
      NOX_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "PARSER",
        "parse_primary",
        "expressão retornou: %s",
        node ? "OK" : "NULL"
      );

      NOX_DEBUG_LOG(NOX_DEBUG_INFO,
        "PARSER",
        "parse_primary",
        " | pos=%zu",
        p->pos
      );

      NOX_DEBUG_LOG(
        NOX_DEBUG_TRACE | NOX_DEBUG_INFO,
        "", "",
        "\n"
      );

      if (node == NULL)
        { NOX_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "PARSER",
            "parse_primary",
            "node = NULL\n"
          );
          return NULL; }

      return node;
    }
    else if (current->type == NOX_WHILE) {
      // while statement
      NOX_MEM_FREE(node);
      node = NoxParser_parse_while(p);

      NOX_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "PARSER",
        "parse_primary",
        "expressão retornou: %s",
        node ? "OK" : "NULL"
      );

      NOX_DEBUG_LOG(NOX_DEBUG_INFO,
        "PARSER",
        "parse_primary",
        " | pos=%zu",
        p->pos
      );

      NOX_DEBUG_LOG(
        NOX_DEBUG_TRACE | NOX_DEBUG_INFO,
        "", "",
        "\n"
      );

      if (node == NULL)
        { NOX_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "PARSER",
            "parse_primary",
            "node = NULL\n"
          );
          return NULL; }

      return node;
    }
    else if (current->type == NOX_LPAREN) {
      // '('
      current = NoxParser_advance(p, 0);
      NOX_MEM_FREE(node);
      node = NoxParser_parse_logical_or(p);
      NOX_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "PARSER",
        "parse_primary",
        "expressão retornou: %s",
        node ? "OK" : "NULL"
      );

      NOX_DEBUG_LOG(NOX_DEBUG_INFO,
        "PARSER",
        "parse_primary",
        " | pos=%zu",
        p->pos
      );

      NOX_DEBUG_LOG(
        NOX_DEBUG_TRACE | NOX_DEBUG_INFO,
        "", "",
        "\n"
      );

      if (node == NULL)
        { NOX_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "PARSER",
            "parse_primary",
            "node = NULL\n"
          );
          return NULL; }

      current = NoxParser_peek(p, 0);
      if (current == NULL) 
      { NOX_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "PARSER",
            "parse_primary",
            "current = NULL\n"
          );
        NoxParser_ast_free(node);
        return NULL; }

      // Token esperado: ')'
      else if (!NoxParser_expect(
          p,
          NOX_RPAREN,
          "'(' not closed"
        )) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_TRACE,
          "PARSER",
          "parse_primary",
          "current entrou no if de parênteses\n"
        );
        NoxParser_ast_free(node);
        return NULL;
      }

      NoxParser_advance(p, 0);
      return node;
    } 
    else if (
      current->type == NOX_MINUS &&
      (
        NoxParser_match(p, NOX_LITERAL, 1) ||
        NoxParser_match(p, NOX_IDENTIFIER, 1)
      )
    ) {
      const NoxObject_token* next =
        NoxParser_peek(p, 1);

      if (next != NULL && 
          next->type == NOX_LITERAL &&
          ( 
            next->literal_type == NOX_VALUE_INT_LITERAL ||
            next->literal_type == NOX_VALUE_FLOAT_LITERAL
          )
      ) {
        // Mounts node completely and returns
        NoxObject_token* t =
          NoxParser_peek(p, 0);
        
        t->length /*1 of minus + 'next' length*/ 
          += next->length;

        /* copies the literal type of 'next' token */
        t->literal_type = next->literal_type;

        node->type = NOX_AST_LITERAL;
        node->data.token = t;

        /* consumes operator and literal */
        NoxParser_advance(p, 2);
        return node;
      }

      else if (next != NULL && 
               next->type == NOX_IDENTIFIER)
      {
        // Mounts node completely and returns
        NoxObject_token* t =
          NoxParser_peek(p, 0);

        /* consumes operator */
        NoxParser_advance(p, 1);

        t->length += next->length;
        t->literal_type = next->literal_type;

        node->type = NOX_AST_UNARY;
        node->data.token = t;

        node->data.unary.token = t;
        node->data.unary.operand = NOX_AST_MINUS;
        node->data.unary.operation =
          NoxParser_parse_primary_ex(p, "expression after '-'");

        if (node->data.unary.operation == NULL)
        { /* error already registered */
          NoxParser_ast_free(node);
          return NULL; }
      }
      else {
        /* error -> expected expression */
        if (error_ok) {
          /* next token after minus */
          NoxObject_token* anchor = 
            NoxParser_peek(p, 1);
          int steps = 2;

          if (anchor == NULL ||
              anchor->type == NOX_NEW_LINE ||
              anchor->type == NOX_EOF_TOKEN)
          {
            anchor = current;
            steps = 1;
          }

          NoxParser_advance(p, steps);

          int c_start = anchor->column;
          int c_end = anchor->column + anchor->length;

          // The literal token holds only the content; highlight the quotes too.
          if (
            anchor->type == NOX_LITERAL &&
            anchor->literal_type == NOX_VALUE_STRING_LITERAL
          ) {
            c_start -= 1;
            c_end += 1;
          }

          while (
            !NoxParser_match(p, NOX_EOF_TOKEN, 0) &&
            !NoxParser_match(p, NOX_NEW_LINE, 0) &&
            !NoxParser_match(p, NOX_SEMICOLON, 0)
          ) {
            c_end += NoxParser_peek(p, 0)->length;
            NoxParser_advance(p, 0);
          }

          NoxError_free(
            NoxParser_create_error(
              p, NULL,
              NOX_ERROR,
              NOX_ERROR_SYNTAX,
              anchor->line,
              c_start,
              c_end,
              "unexpected expression after \"-\""
            )
          );
        }
        NOX_MEM_FREE(node); 
        return NULL; 
      }
    }
    else { 
    NOX_DEBUG_LOG(NOX_DEBUG_INFO,
      "PARSER",
      "parse_primary_ex",
      "token desconhecido\n"
    );

    if (error_ok) {
      char label[64];
      NoxParser_token_label(current, label, sizeof(label));

      /*
      Nox_NEW_LINE/EOF não têm largura visível: quando o erro é
      contextual, ancora no token anterior (o operador).
      */
      NoxObject_token* anchor = current;
      if (expected != NULL &&
          (current->type == NOX_NEW_LINE ||
           current->type == NOX_EOF_TOKEN)) {
        NoxObject_token* prev = NoxParser_peek(p, -1);
        if (prev != NULL &&
            prev->type != NOX_NEW_LINE &&
            prev->line == current->line)
          { anchor = prev; }
      }

      NoxObject_error* e = NULL;

      if (expected != NULL) {
        e = NoxParser_create_error(
          p, NULL,
          NOX_ERROR,
          NOX_ERROR_SYNTAX,
          (int)anchor->line,
          (int)anchor->column,
          (int)(anchor->column + anchor->length),
          "expected %s, found %s",
          expected, label
        );
      }
      else {
        e =
        NoxParser_create_error(
          p, NULL,
          NOX_ERROR,
          NOX_ERROR_SYNTAX,
          (int)anchor->line,
          (int)anchor->column,
          (int)(anchor->column + anchor->length),
          "unexpected %s",
          label
        );
      }

      if (e == NULL) { NOX_MEM_FREE(node); return NULL;}

      NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
        "PARSER",
        "parse_primary",
        "Registro: %p\n",
        (void*)e
      );
      NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
        "PARSER",
        "parse_primary",
        "Primeiro fatal: %p\n",
        (void*)NoxError_get_first(p->errors->registry)
      );

      NoxError_free(e);
      NOX_MEM_FREE(node); return NULL; 
    }
    else { NOX_MEM_FREE(node); return NULL; }
  }

  NoxParser_advance(p, 0);
  node->data.token = current;
  return node;
} 

static inline NoxObject_AST_node*
  NoxParser_parse_primary(NoxObject_parser_info* p)
    { return NoxParser_parse_primary_ex(p, NULL); }


/*
- Função: NoxParser_parse_program

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Avaliar um programa por completo, gerando
nós AST a cada operação.

- Funcionamento:
1. Valida @p
  Se não: retorna NULL

2. Aloca o array nó AST principal em
$main_node
  Se NULL: retorna NULL

3. Cria o array de nós AST em $main_node->statements
  Se NULL: libera $main_node e retorna NULL

4. Inicia o loop principal com condição de
parada quando o token atual não existe ou
seu tipo é EOF_TOKEN

5. Pula tokens de tipo Nox_NEW_LINE

6. Cria um nó AST e identifica seu tipo
correspondente ao tipo do token atual,
chamando a função correta para cada caso.
  Se for NULL: libera $main_node e retorna NULL

7. Adiciona o nó AST ao nó principal $main_node
  Se não: libera $main_node->statements e $main_node
    e retorna NULL

8. Retorna $main_node

- Consumo de tokens:
  - Tokens de todas as outras funções de parsing

- Retorno:
  * Ponteiro para o nó AST de programa (array de nós AST, NoxObject_AST_program*)
  ! NULL
*/
/*
- Função: NoxParser_program_destructor

- Parâmetros:
  @element - Endereço de um slot do array de
             statements (contendo NoxObject_AST_node*).

- Objetivo:
Destrutor usado por NoxObject_dynamic_array para liberar cada
nó AST guardado no programa.

- Funcionamento:
1. Se @element for NULL: não faz nada.

2. Lê o ponteiro do slot e chama
   NoxParser_ast_free para liberar a árvore.

- Retorno:
  void

- Notas:
  * O array já foi criado com este destrutor em
    NoxParser_parse_program, então uma falha
    posterior basta chamar NoxDynaArr_free.
*/
static inline void
  NoxParser_program_destructor(void* element) {
  if (element == NULL) return;

  NoxObject_AST_node* node = *(NoxObject_AST_node**)element;
  NoxParser_ast_free(node);
}

static inline NoxObject_AST_program*
  NoxParser_parse_program(NoxObject_parser_info* p) {
  if (!NoxParser_is_info_valid(p))
    { NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "PARSER",
        "parse_program",
        "NoxObject_parser_info (p) is null\n"
      );
      return NULL; }

  const NoxObject_token* debug_token =
      NoxParser_peek(p, 0);
  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_program",
    "tokens=%zu | primeiro=%s (%s)\n",
    p->count,
    NoxDebug_show_token(debug_token),
    NoxDebug_token_type_name(
      debug_token != NULL 
      ? debug_token->type : NOX_EOF_TOKEN
    )
  );

  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "PARSER",
    "parse_program",
    "alocando 'main_node'\n"
  );
  NoxObject_AST_program* main_node = (NoxObject_AST_program*)\
      NOX_MEM_ALLOC(sizeof(NoxObject_AST_program));
  if (main_node == NULL)
    { NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "PARSER",
        "parse_program",
        "\nerro ao alocar 'main_node'\n"
      );
      return NULL; }

  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "PARSER",
    "parse_program",
    "'main_node' alocado\n"
  );

  main_node->statements = 
    NoxDynaArr_create(sizeof(NoxObject_AST_node*),
    NULL,
    NoxParser_program_destructor,
    NULL
  );

  if (main_node->statements == NULL)
    { NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "PARSER",
        "parse_program",
        "\nerro ao criar 'main_node->statements'\n"
      );
      NOX_MEM_FREE(main_node);
      return NULL; }

  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "PARSER",
    "parse_program",
    "iniciando loop principal\n"
  );
  while (
    NoxParser_peek(p, 0) != NULL &&
    NoxParser_peek(p, 0)->type != NOX_EOF_TOKEN
  ) {
    char token[128];
    snprintf(
      token, sizeof(token),
      "%.*s",
      (int)NoxParser_peek(p, 0)->length, 
      NoxParser_peek(p, 0)->start
    );
    NOX_DEBUG_LOG(NOX_DEBUG_VERIFY | NOX_DEBUG_INFO,
      "PARSER",
      "parse_program",
      "Index: %zu | Token: %s | Texto: '%s'\n",
      p->pos,
      NoxDebug_show_token(NoxParser_peek(p, 0)),
      (token[0] == '\n' ? "\\n" : token)
    );
    if (NoxParser_match(p, NOX_NEW_LINE, 0) ||
        NoxParser_match(p, NOX_SEMICOLON, 0)) {
      NoxParser_advance(p, 0);
      continue;
    }

    NoxObject_AST_node* node = NULL;
    if (
      (
        NoxParser_match(p, NOX_IDENTIFIER, 0) &&
        (NoxParser_match(p, NOX_INCREMENT, 1) ||
         NoxParser_match(p, NOX_DECREMENT, 1))
      )
      ||
      (
        (NoxParser_match(p, NOX_INCREMENT, 0) ||
         NoxParser_match(p, NOX_DECREMENT, 0)) &&
        NoxParser_match(p, NOX_IDENTIFIER, 1)
      )
    ) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "PARSER",
        "parse_program",
        "iniciando 'parse_incdec'\n"
      );
      node = NoxParser_parse_incdec(p);
    }

    else if (
      NoxParser_match(p, NOX_DECL, 0) &&
      (
        NoxParser_match(p, NOX_CONST_MOD, 1) ||
        NoxParser_match(p, NOX_IDENTIFIER, 1)
      )
    ) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "PARSER",
        "parse_program",
        "iniciando 'parse_decl'\n"
      );
      node = NoxParser_parse_decl(p); 
    }

    else if (
      ( NoxParser_match(p, NOX_CONST_MOD, 0) &&
        NoxParser_match(p, NOX_IDENTIFIER, 1) ) ||
      (
        NoxParser_match(p, NOX_IDENTIFIER, 0) &&
        (
          NoxParser_is_assign_operator(
            NoxParser_peek(p, 1),
            1, 1, 1, 1, 1, 1
          ) ||
          NoxParser_match(p, NOX_PIPE, 1)
        )
      )
    ) { 
      NOX_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "PARSER",
        "parse_program",
        "iniciando 'parse_assignment'\n"
      );
      node = NoxParser_parse_assignment(p); 
    }

    // Numeric literals share the expression path with parse_block.
    else if (p->tokens[p->pos].type == NOX_LITERAL &&
    (
      p->tokens[p->pos].literal_type == NOX_VALUE_INT_LITERAL ||
      p->tokens[p->pos].literal_type == NOX_VALUE_FLOAT_LITERAL
    ))
    { 
      NOX_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "PARSER",
        "parse_program",
        "iniciando 'parse_expression'\n"
      );
      node = NoxParser_parse_expression(p); 
    }

    else if (p->tokens[p->pos].type == NOX_IF) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "PARSER",
        "parse_program",
        "iniciando 'parse_condition'\n"
      );

      node = NoxParser_parse_condition(p); 
    }

    else if (p->tokens[p->pos].type == NOX_LBRACE) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "PARSER",
        "parse_program",
        "iniciando 'parse_block_node'\n"
      );

      node = NoxParser_parse_block_node(p);
    }

    else if (p->tokens[p->pos].type == NOX_WHILE) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "PARSER",
        "parse_program",
        "iniciando 'parse_while'\n"
      );

      node = NoxParser_parse_while(p);
    }

    else {
      NOX_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "PARSER",
        "parse_program",
        "iniciando 'parse_primary'\n"
      );
      node = NoxParser_parse_primary(p); 
    }
    
    NOX_DEBUG_LOG(NOX_DEBUG_INFO,
      "PARSER",
      "parse_program",
      "expression: %s (%s) | pos=%zu\n",
      node ? "OK" : "NULL",
      NoxDebug_show_ast_type(node),
      p->pos
    );
    if (node == NULL)
      { NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "PARSER",
          "parse_program",
          "node = null\n"
        );

        if (p->diagnostic) {
          while (
            !NoxParser_match(p, NOX_NEW_LINE, 0) &&
            !NoxParser_match(p, NOX_RBRACE, 0) &&
            !NoxParser_match(p, NOX_EOF_TOKEN, 0) &&
            !NoxParser_match(p, NOX_SEMICOLON, 0)
          ) { NoxParser_advance(p, 0); }
          
          if (!NoxParser_match(p, NOX_EOF_TOKEN, 0))
            { NoxParser_advance(p, 0); }
          continue;
        }
        NoxDynaArr_free(main_node->statements);
        NOX_MEM_FREE(main_node);
        return NULL; }

    if (!NoxDynaArr_push(main_node->statements, &node, sizeof(NoxObject_AST_node*)))
      { NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "PARSER",
          "parse_program",
          "erro ao adicionar 'node' em 'main_node->statements'\n"
        );
        NoxDynaArr_free(main_node->statements);
        NoxParser_ast_free(node);
        NOX_MEM_FREE(main_node);
        return NULL; }
  }

  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY | NOX_DEBUG_INFO,
    "PARSER",
    "parse_program",
    "final: %zu statements na AST\n",
    main_node->statements->count
  );
  // DEBUG FINAL
  NoxDebug_show_program(main_node);
  return main_node;
}
// =======================