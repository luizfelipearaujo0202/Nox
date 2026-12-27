#pragma once

// parser.h

#include "../parser/parser_aux.h"
#include "../parser/parser_cond.h"
#include "../parser/parser_expr.h"
#include "../parser/parser_block.h"
#include "../parser/parser_assign.h"
#include "../parser/parser_control.h"
#include "../parser/parser_flow.h"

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
      ? debug_token->type : NOX_TOKEN_EOF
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
    NoxParser_peek(p, 0)->type != NOX_TOKEN_EOF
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
    if (NoxParser_match(p, NOX_TOKEN_NEW_LINE, 0) ||
        NoxParser_match(p, NOX_TOKEN_SEMICOLON, 0)) {
      NoxParser_advance(p, 0);
      continue;
    }

    NoxObject_AST_node* node = NULL;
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
      NoxParser_match(p, NOX_TOKEN_DECL, 0) &&
      (
        NoxParser_match(p, NOX_TOKEN_CONST_MOD, 1) ||
        NoxParser_match(p, NOX_TOKEN_IDENTIFIER, 1)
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
      ( NoxParser_match(p, NOX_TOKEN_CONST_MOD, 0) &&
        NoxParser_match(p, NOX_TOKEN_IDENTIFIER, 1) ) ||
      (
        NoxParser_match(p, NOX_TOKEN_IDENTIFIER, 0) &&
        (
          NoxParser_is_assign_operator(
            NoxParser_peek(p, 1),
            1, 1, 1, 1, 1, 1
          ) ||
          NoxParser_match(p, NOX_TOKEN_PIPE, 1)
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
    else if (p->tokens[p->pos].type == NOX_TOKEN_LITERAL &&
    (
      p->tokens[p->pos].literal_type == NOX_TOKEN_LIT_INT ||
      p->tokens[p->pos].literal_type == NOX_TOKEN_LIT_FLOAT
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

    else if (p->tokens[p->pos].type == NOX_TOKEN_IF) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "PARSER",
        "parse_program",
        "iniciando 'parse_condition'\n"
      );

      node = NoxParser_parse_if(p); 
    }

    else if (p->tokens[p->pos].type == NOX_TOKEN_LBRACE) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "PARSER",
        "parse_program",
        "iniciando 'parse_block_node'\n"
      );

      node = NoxParser_parse_block_node(p);
    }

    else if (p->tokens[p->pos].type == NOX_TOKEN_FOR) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "PARSER",
        "parse_program",
        "iniciando 'parse_while'\n"
      );

      node = NoxParser_parse_for(p);
    }

    else if (p->tokens[p->pos].type == NOX_TOKEN_WHILE) {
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
            !NoxParser_match(p, NOX_TOKEN_NEW_LINE, 0) &&
            !NoxParser_match(p, NOX_TOKEN_RBRACE, 0) &&
            !NoxParser_match(p, NOX_TOKEN_EOF, 0) &&
            !NoxParser_match(p, NOX_TOKEN_SEMICOLON, 0)
          ) { NoxParser_advance(p, 0); }
          
          if (!NoxParser_match(p, NOX_TOKEN_EOF, 0))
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