#pragma once

#include "parser_aux.h"

#include "../structures/structures.h"
#include "../structures/ast_structures.h"

#include "../aux_files/globals.h"

#include "parser_flow.h"

#include "parser_block.h"
#include "parser_cond.h"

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
- Função: NoxParser_parse_for

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Analisar um laço 'for' e construir um nó
NOX_AST_FOR com inicialização, condição,
incremento e corpo.

- Funcionamento:
1. Valida @p. Se inválido: retorna NULL.

2. Confirma que o token atual é FOR, guarda-o em
   $for_token e consome 'for'; pula NEW_LINEs.

3. Se o próximo token for '{', EOF ou NEW_LINE:
   registra erro "expected expression after \"for\""
   e retorna NULL.

4. Valida o início da inicialização: aceita ';'
   (init vazio) ou IDENT seguido de '|' / '=';
   caso contrário registra erro
   "invalid initialization in 'for' statement".

5. Obtém $init com NoxParser_parse_assignment
   (pode ser NULL) e exige ';' depois dele,
   seguido de NoxParser_advance para consumir o ';'.

6. Se o token atual não for ';', obtém $condition
   com NoxParser_parse_logical_or; senão $condition
   é NULL. Exige o segundo ';' e consome-o.

7. Se o token atual não for '{', EOF ou NEW_LINE,
   obtém $increment com NoxParser_parse_assignment;
   senão $increment é NULL.

8. Pula NEW_LINEs, incrementa @p->loop_depth,
   parseia o corpo com NoxParser_parse_block e
   decrementa @p->loop_depth.

9. Aloca o nó NOX_AST_FOR e preenche for_token,
   init, condition, increment e body.

- Consumo de tokens:
  - FOR
  - Tokens de NoxParser_parse_assignment (init)
  - ';'
  - Tokens de NoxParser_parse_logical_or (condition)
  - ';'
  - Tokens de NoxParser_parse_assignment (increment)
  - Tokens de NoxParser_parse_block

- Retorno:
  * Ponteiro para o nó AST (NoxObject_AST_node*)
  ! NULL

- Notas:
  * init, condition e increment podem ser NULL;
    apenas o corpo é obrigatório.
  * loop_depth habilita 'break'/'continue' no corpo.
  * Em caso de falha, libera os nós já obtidos
    (init, condition, increment, body).
  * Implementação em andamento em parser_flow.c:
    init e condition estão feitos; increment, corpo
    e montagem do nó ainda pendentes.
*/
NoxObject_AST_node* NoxParser_parse_for
  (NoxObject_parser_info* p);
/* -------------------------------------------- */