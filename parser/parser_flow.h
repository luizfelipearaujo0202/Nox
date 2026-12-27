#pragma once

#include "parser_aux.h"

#include "../structures/structures.h"
#include "../structures/ast_structures.h"

#include "../aux_files/globals.h"

#include "parser_flow.h"

#include "parser_block.h"
#include "parser_cond.h"

/*
- Função: NoxParser_parse_condition

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Analisar uma condição 'if' e construir um nó
NOX_AST_IF com condição, bloco 'then' e, opcionalmente,
ramo 'else'/'else if'.

- Funcionamento:
1. Valida @p. Se inválido: retorna NULL.

2. Confirma que o token atual é IF, guarda-o em
   $if_token e consome 'if'.

3. Se o próximo token for '{', EOF ou NEW_LINE:
   registra erro "expected expression after \"if\""
   e retorna NULL.

4. Obtém a condição com NoxParser_parse_logical_or.
   Se NULL: retorna NULL.

5. Pula NEW_LINEs e obtém o bloco 'then' com
   NoxParser_parse_block. Se falhar: libera condition
   e retorna NULL.

6. Se encontrar ELSE:
   - consome 'else' e pula NEW_LINEs;
   - se vier outro IF, parseia como 'else if'
     (recursão em parse_condition);
   - senão, parseia bloco 'else' com parse_block.

7. Aloca o nó NOX_AST_IF e preenche if_token,
   condition, then_branch, else_branch e else_token.

- Consumo de tokens:
  - IF
  - Tokens de NoxParser_parse_logical_or
  - Tokens de NoxParser_parse_block
  - (opcional) ELSE + bloco/if

- Retorno:
  * Ponteiro para o nó AST (NoxObject_AST_node*)
  ! NULL
*/
NoxObject_AST_node* NoxParser_parse_condition
  (NoxObject_parser_info* p);
/* -------------------------------------------- */

/*
- Função: NoxParser_parse_while

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Analisar um laço 'while' e construir um nó
NOX_AST_WHILE com condição e corpo.

- Funcionamento:
1. Valida @p. Se inválido: retorna NULL.

2. Confirma que o token atual é WHILE, guarda-o em
   $while_token e consome 'while'.

3. Pula NEW_LINEs. Se o próximo token for '{', EOF
   ou NEW_LINE: registra erro
   "expected expression after \"while\"" e retorna NULL.

4. Obtém a condição com NoxParser_parse_logical_or.
   Se NULL: retorna NULL.

5. Pula NEW_LINEs, incrementa @p->loop_depth, parseia
   o corpo com NoxParser_parse_block e decrementa
   @p->loop_depth.

6. Se o corpo falhar: libera condition e retorna NULL.

7. Aloca o nó NOX_AST_WHILE e preenche while_token,
   condition e body.

- Consumo de tokens:
  - WHILE
  - Tokens de NoxParser_parse_logical_or
  - Tokens de NoxParser_parse_block

- Retorno:
  * Ponteiro para o nó AST (NoxObject_AST_node*)
  ! NULL

- Notas:
  * loop_depth habilita 'break'/'continue' dentro do corpo.
*/
NoxObject_AST_node* NoxParser_parse_while
  (NoxObject_parser_info* p);
/* -------------------------------------------- */

/*
- Função: NoxParser_parse_jump

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Parsear 'break'/'continue' e rejeitar uso fora de loop.

- Funcionamento:
1. Valida @p e lê token atual.
2. Consome o token.
3. Se @p->loop_depth == 0: emite erro de sintaxe e retorna NULL.
4. Aloca nó AST_BREAK ou AST_CONTINUE com o token.

- Retorno:
  * Ponteiro para o nó AST (NoxObject_AST_node*)
  ! NULL
*/
NoxObject_AST_node* NoxParser_parse_jump
  (NoxObject_parser_info* p);
/* -------------------------------------------- */