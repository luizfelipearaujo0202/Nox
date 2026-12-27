#pragma once

#include "parser_aux.h"
#include "parser_cond.h"
#include "parser_expr.h"

#include "../structures/structures.h"
#include "../structures/ast_structures.h"

#include "../aux_files/globals.h"

/*
- Função: NoxParser_parse_decl

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Analisar e construir uma declaração
incompleta de uma variável.
*/
NoxObject_AST_node* NoxParser_parse_decl
  (NoxObject_parser_info* p);
/* -------------------------------------------- */

/*
- Função: NoxParser_parse_compound_assignment

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Analisar e construir instruções completas 
da linguagem, como atribuições
compostas.

- Funcionamento:
1. Valida @p
  Se inválido: retorna NULL

2. Consome identificador com NoxParser_parse_primary_ex
  Se NULL: retorna NULL

3. Verifica possível declaração de variável com match('|')
  Se sim: erro "cannot declare identifier '%.*s' with arithmetic assign operator '%s'"

- Consumo de tokens:
  - Nox_IDENTIFIER
  - PLUS_ASSIGN
  - MINUS_ASSIGN
  - STAR_ASSIGN
  - SLASH_ASSIGN
  - PERCENT_ASSIGN
  - Tokens de NoxParser_parse_primary
  - Tokens de NoxParser_parse_expression

- Retorno:
  * Ponteiro para o nó AST (NoxObject_AST_node*)
  ! NULL
*/
NoxObject_AST_node* NoxParser_parse_compound_assignment
  (NoxObject_parser_info* p);
/* -------------------------------------------- */

/*
- Função: NoxParser_parse_assignment

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Analisar e construir instruções completas
da linguagem, como atribuições

- Funcionamento:
1. Valida @p
  Se inválido: retorna NULL

2. Verifica se token atual não é um identificador mas
é um sinal de atribuição
  Se sim: registra erro de atribuição inesperada 
    e retorna NULL

3. Consome identificador com NoxParser_parse_primary
  Se NULL: retorna NULL

4. Verifica se token atual é um sinal de atribuição
  Se não: libera $identifier e retorna NULL

5. Consome o sinal de atribuição

6. Consome valor com NoxParser_parse_expression
  Se NULL: libera $identifier e retorna NULL

7. Verifica se token final é '\n' ou EOF
  Se não: registra erro de token inesperado após
    expressão, libera $identifier e $value e
    retorna NULL

8. Cria novo nó AST cujo tipo é Nox_AST_ASSIGNMENT
e atribui $identifier e $value ao nó

9. Retorna nó AST

- Consumo de tokens:
  - Nox_IDENTIFIER
  - ASSIGN
  - Tokens de NoxParser_parse_primary
  - Tokens de NoxParser_parse_expression

- Retorno:
  * Ponteiro para o nó AST (NoxObject_AST_node*)
  ! NULL
*/
NoxObject_AST_node* NoxParser_parse_assignment
  (NoxObject_parser_info* p);
/* -------------------------------------------- */