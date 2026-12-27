#pragma once

#include "../structures/ast_structures.h"

/*
- Função: NoxParser_parse_factor

- Parâmetros:
  @p - Informações do parser

- Objetivo:
Analisar e construir nós AST para operações
de multiplicação e divisão, respeitando sua
precedência sobre adição e subtração.

- Funcionamento:
1. Valida @p.
  Se inválido: retorna NULL.

2. Obtém o nó esquerdo usando
NoxParser_get_left_node.
  Se NULL: retorna NULL.

3. Captura o token atual com NoxParser_peek
e guarda em $current.
  Se NULL: retorna $left.

4. Entra em loop enquanto $current representar
um operador de multiplicação ou divisão.

5. Para cada operador encontrado:
  - Determina o operador AST correspondente.
  - Avança o parser para consumir o operador.
  - Obtém o operando direito usando
    NoxParser_get_right_node.
  - Se o operando direito for NULL:
    libera $left e retorna NULL.
  - Aloca um novo nó Nox_AST_BINARY.
  - Associa $left, o operador e o operando direito.
  - Atualiza $left para o novo nó.
  - Atualiza $current com o próximo token.

6. Retorna $left, que representa a raiz
da subárvore construída.

- Consumo de tokens:
  - STAR
  - DIVIDE
  - Tokens consumidos por
    NoxParser_get_left_node e
    NoxParser_get_right_node.

- Retorno:
  * Ponteiro para o nó AST (NoxObject_AST_node*)
  ! NULL

- Notas:
  * Implementa associatividade à esquerda.
  * Respeita a precedência de multiplicação
    e divisão sobre adição e subtração.
  * Libera os nós já construídos em caso
    de falha ao obter o operando direito
    ou alocar o novo nó.
*/
NoxObject_AST_node*
  NoxParser_parse_factor(NoxObject_parser_info* p);
/* -------------------------------------------- */

/*
- Função: NoxParser_parse_expression

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Analisar e construir os nós AST para
operações aritméticas de adição e subtração

- Funcionamento:
1. Valida @p
  Se inválido: retorna NULL

2. Obtém $left usando NoxParser_parse_factor
  Se NULL: retorna NULL

3. Coleta token atual com NoxParser_peek e
guarda em $current
  se NULL: retorna $left

4. Entra em loop enquanto o token atual for um
operador aditivo (+ ou -)

5. Para cada operador:
  - Identifica operador AST via 
    NoxParser_get_ast_operator; se falso, 
    retorna NULL
  - Avança o parser
  - Obtém $right usando NoxParser_parse_factor;
    se NULL: libera $left e retorna NULL
  - Combina ambos em um novo nó AST do tipo 
    Nox_AST_BINARY

6. Retorna a árvore resultante $left

- Consumo de tokens:
  - PLUS
  - MINUS
  - Tokens de NoxParser_parse_factor

- Retorno:
  * Ponteiro para o nó AST (NoxObject_AST_node*)
  ! NULL

- Notas:
  * Implementa associatividade à esquerda.
  * Possui precendência menor que os fatores
    (multiplicação e divisão)
*/
NoxObject_AST_node*
  NoxParser_parse_expression(NoxObject_parser_info* p);
/* -------------------------------------------- */

/*
- Função: NoxParser_parse_incdec

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Reconhecer as formas de incremento e decremento
(x++, x--, ++x e --x) e transformá-las em um nó
de atribuição equivalente a x = x +/- 1.

- Funcionamento:
1. Valida @p.
   Se inválido: retorna NULL.

2. Observa o token atual e o próximo para
   decidir se o operador vem depois do
   identificador ($incdec_after) ou antes dele.

3. Se não houver Nox_INCREMENT/Nox_DECREMENT em nenhuma
   das duas posições: retorna NULL sem consumir
   tokens (a expressão não é um inc/dec).

4. Se houver operador mas nenhum Nox_IDENTIFIER
   imediatamente antes/depois: registra erro de
   sintaxe e retorna NULL.

5. Monta a subárvore:
   - $one: nó Nox_AST_LITERAL com o literal '1';
   - $ident_bin: Nox_AST_BINARY (identificador +/- 1);
   - $ident_attr: Nox_AST_IDENTIFIER (alvo da escrita);
   - $node: Nox_AST_ASSIGNMENT ligando $ident_attr a
     $ident_bin.

6. Consome dois tokens (identificador e operador)
   e retorna $node.

- Consumo de tokens:
  - Nox_IDENTIFIER
  - Nox_INCREMENT
  - Nox_DECREMENT

- Retorno:
  * Ponteiro para o nó AST (NoxObject_AST_node*)
  ! NULL

- Notas:
  * A checagem de tipo (ex.: x = "a"; x++) fica
    para o executor; o parser só monta o nó.
  * Em caso de falha de alocação, libera os nós
    já criados antes de retornar NULL.
*/
NoxObject_AST_node*
  NoxParser_parse_incdec
  (NoxObject_parser_info* p);
/* -------------------------------------------- */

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
NoxObject_AST_node*
  NoxParser_parse_primary_ex(
    NoxObject_parser_info* p,
    const char* expected
  );

static inline NoxObject_AST_node*
  NoxParser_parse_primary(NoxObject_parser_info* p)
    { return NoxParser_parse_primary_ex(p, NULL); }

/* -------------------------------------------- */