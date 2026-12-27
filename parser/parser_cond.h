#pragma once

#include "parser_aux.h"

#include "../structures/ast_structures.h"

/*
- Função: NoxParser_parse_if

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
NoxObject_AST_node* NoxParser_parse_if
  (NoxObject_parser_info* p);
/* -------------------------------------------- */

/*
- Função: NoxParser_ast_copier

- Parâmetros:
  @dest - Endereço do slot de destino
          (NoxObject_AST_node**)
  @src  - Endereço do slot de origem
          (NoxObject_AST_node* const*)

- Objetivo:
Fazer deep-copy de um nó AST para dentro de um
array de statements, preservando filhos e blocos.

- Funcionamento:
1. Se @dest ou @src forem NULL: retorna falso.

2. Se o nó de origem for NULL: grava NULL em
   @dest e retorna verdadeiro.

3. Aloca $d e copia o tipo; a cópia dos campos
   depende de @s->type:
   - Nox_LITERAL/Nox_IDENTIFIER: só o token;
   - UNARY: copia data.unary.operation;
   - BINARY: copia left e right;
   - BLOCK: recria o array de statements;
   - ASSIGNMENT: copia identifier e value;
   - IF: copia condition, then_branch e
     else_branch;
   - WHILE: copia condition e body.

4. Grava $d em @dest e retorna verdadeiro.

- Retorno:
  Booleano (Nox_BooleanType)
  * NOX_BOOL_TRUE
  ! NOX_BOOL_FALSE

- Notas:
  * @dest e @src são endereços de slots do tipo
    NoxObject_AST_node*, exatamente como NoxDynaArr_push
    fornece ((char*)data + n*element_size).
  * Em falha, libera o que já foi alocado.
*/
Nox_BooleanType NoxParser_ast_copier
  (void* dest, const void* src);
/* -------------------------------------------- */

/*
- Função: NoxParser_ast_destructor

- Parâmetros:
  @element - Endereço de um slot do array,
             contendo NoxObject_AST_node*.

- Objetivo:
Destrutor dos arrays de statements usados em
blocos, if e while.

- Funcionamento:
1. Se @element for NULL: não faz nada.

2. Chama NoxParser_ast_free no nó apontado.

- Retorno:
  void

- Notas:
  * É passado a NoxDynaArr_create junto com
    NoxParser_ast_copier.
*/
void NoxParser_ast_destructor
  (void* element);
/* -------------------------------------------- */

/*
=========================
===    CONDITIONAL    ===
=========================
- Contém funções que envolvem tokens condicionais:
  IF,
  ELSE,
  EQUAL,
  NOT_EQUAL,
  GREATER,
  LESS,
  GREATER_EQUAL,
  LESS_EQUAL
*/
/*
- Função: NoxParser_parse_comparison

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Analisar uma condição e retornar um
nó relativo a ela

- Funcionamento:
1. Valida @p
  Se inválido: retorna NULL

2. Obtém $left com NoxParser_parse_expression
  Se NULL: retorna NULL

3. Coleta $current com NoxParser_peek
  Se NULL: retorna $left

4. Inicia loop principal
  - Identifica operador lógico
  - Consome-o
  - Obtém $right com NoxParser_parse_expression
    Se NULL: retorna NULL
  - Aloca nó AST $node
    Se NULL: retorna NULL
  - Configura $node
  - Atribui $node a $left
  - Atribui o token atual a $current

5. Retorna $left

- Consumo de tokens:
  - EQUAL
  - NOT_EQUAL
  - GREATER
  - LESS
  - GREATER_EQUAL
  - LESS_EQUAL
  - Tokens de NoxParser_parse_expression

- Retorno:
  * Ponteiro para o nó AST (NoxObject_AST_node*)
  ! NULL

- Notas:
  * Implementa associatividade à esquerda.
  * Possui precendência menor que operadores aritméticos
*/
NoxObject_AST_node* NoxParser_parse_comparison
  (NoxObject_parser_info* p);
/* -------------------------------------------- */

/*
- Função: NoxParser_parse_logical_and

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Analisar expressões com o operador 'and', montando
nós NOX_AST_BINARY com NOX_AST_OP_AND.

- Funcionamento:
1. Valida @p. Se inválido: retorna NULL.

2. Obtém $left com NoxParser_parse_unary.
   Se NULL: retorna NULL.

3. Captura o token atual. Se NULL: libera $left e
   retorna NULL.

4. Enquanto o token atual for AND:
   - consome 'and';
   - obtém $right com NoxParser_parse_unary;
   - se NULL: libera $left e retorna NULL;
   - aloca nó NOX_AST_BINARY (left, NOX_AST_OP_AND, right);
   - atualiza $left e o token atual.

5. Retorna $left.

- Consumo de tokens:
  - AND
  - Tokens de NoxParser_parse_unary

- Retorno:
  * Ponteiro para o nó AST (NoxObject_AST_node*)
  ! NULL

- Notas:
  * Implementa associatividade à esquerda.
  * Precedência maior que OR e menor que NOT.
  * Libera $left em caso de falha de alocação.
*/
NoxObject_AST_node* NoxParser_parse_logical_and
  (NoxObject_parser_info* p);
/* -------------------------------------------- */

/*
- Função: NoxParser_parse_logical_or

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Analisar expressões com o operador 'or', montando
nós NOX_AST_BINARY com NOX_AST_OP_OR. É o nível mais externo
da precedência do parser.

- Funcionamento:
1. Valida @p. Se inválido: retorna NULL.

2. Obtém $left com NoxParser_parse_logical_and.
   Se NULL: retorna NULL.

3. Captura o token atual. Se NULL: libera $left e
   retorna NULL.

4. Enquanto o token atual for OR:
   - consome 'or';
   - obtém $right com
     NoxParser_parse_logical_and;
   - se NULL: libera $left e retorna NULL;
   - aloca nó NOX_AST_BINARY (left, NOX_AST_OP_OR, right);
   - atualiza $left e o token atual.

5. Retorna $left.

- Consumo de tokens:
  - OR
  - Tokens de NoxParser_parse_logical_and

- Retorno:
  * Ponteiro para o nó AST (NoxObject_AST_node*)
  ! NULL

- Notas:
  * Implementa associatividade à esquerda.
  * É o ponto de entrada para condições (if/while)
    e para o valor de atribuições.
*/
NoxObject_AST_node*NoxParser_parse_logical_or
  (NoxObject_parser_info* p);
/* -------------------------------------------- */

/*
- Função: NoxParser_parse_unary

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Tratar o operador lógico NOT, construindo um nó
NOX_AST_UNARY e avisando sobre negações redundantes.

- Funcionamento:
1. Valida @p. Se inválido: retorna NULL.

2. Varre tokens para trás (ignorando LPAREN) para
   descobrir se a negação vem de um 'not' anterior
   ($came_from_not).

3. Se o token atual não for NOT: delega a
   NoxParser_parse_comparison.

4. Guarda o token NOT, consome-o e obtém o filho
   com uma chamada recursiva a
   NoxParser_parse_unary.

5. Se o filho for uma comparação e a negação não
   vier de outro 'not', registra WARNING sugerindo
   o operador invertido (ex.: "not x == y" ->
   "x != y").

6. Se o filho já for NOX_AST_UNARY com operand NOX_AST_OP_NOT,
   registra WARNING de dupla negação.

7. Preenche o nó com data.token = token NOT,
   data.unary.operation = filho e
   data.unary.operand = NOX_AST_OP_NOT.

- Consumo de tokens:
  - NOT
  - Tokens de NoxParser_parse_comparison

- Retorno:
  * Ponteiro para o nó AST (NoxObject_AST_node*)
  ! NULL

- Notas:
  * Os warnings não impedem a construção do nó.
  * A recursividade permite cadeias de NOT.
*/
NoxObject_AST_node*
  NoxParser_parse_unary
    (NoxObject_parser_info* p);
/* -------------------------------------------- */