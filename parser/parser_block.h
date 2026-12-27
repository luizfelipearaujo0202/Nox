#pragma once

#include "../structures/structures.h"
#include "../structures/ast_structures.h"

/*
- Função: NoxParser_parse_block

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Interpretar um bloco delimitado por '{' e '}' e
devolver a lista de statements como um array de
nós AST.

- Funcionamento:
1. Valida @p. Se inválido: retorna NULL.

2. Espera o '{' com NoxParser_expect; cria a
   nota "opened here" no token de abertura para
   erros de bloco não fechado.

3. Cria o array de nós com copier/destructor de
   condição.

4. Repete até encontrar '}':
   - trata EOF ou 'else' sem '}' como erro
     "expected '}'" (com a nota) e retorna NULL;
   - pula NEW_LINEs;
   - despacha para parse_jump, parse_block_node,
     parse_statement, expressão, literal,
     parse_condition ou parse_logical_or;
   - adiciona o nó ao array e libera o original
     (o array fez deep-copy).

5. Consome o '}' e retorna o array.

- Consumo de tokens:
  - LBRACE / RBRACE
  - Tokens das funções de parsing despachadas

- Retorno:
  * Array de nós (NoxObject_dynamic_array* de
    NoxObject_AST_node*)
  ! NULL

- Notas:
  * Usada por if, while e por blocos soltos.
  * Um 'else' sem bloco aberto é tratado como
    erro e o resto é descartado por
    NoxParser_skip_unclosed_block.
*/
NoxObject_dynamic_array* NoxParser_parse_block
  (NoxObject_parser_info* p);
/* -------------------------------------------- */

/*
- Função: NoxParser_parse_block_node

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Encapsular um bloco de statements em um único nó
NOX_AST_BLOCK, guardando o token '{' de abertura.

- Funcionamento:
1. Valida @p. Se inválido: retorna NULL.

2. Confirma que o token atual é LBRACE; se não
   for: retorna NULL.

3. Guarda o token em $token e obtém os statements
   com NoxParser_parse_block.
   Se falhar: retorna NULL.

4. Aloca o nó $node; se falhar, libera $stmts e
   retorna NULL.

5. Define @node->type = NOX_AST_BLOCK, preenche
   data.block.brace_token e data.block.statements
   e retorna o nó.

- Consumo de tokens:
  - LBRACE e RBRACE (via NoxParser_parse_block)
  - Tokens dos statements internos

- Retorno:
  * Ponteiro para o nó AST (NoxObject_AST_node*)
  ! NULL

- Notas:
  * Diferença para NoxParser_parse_block: aqui o
    resultado é um nó, não o array solto.
*/
NoxObject_AST_node* NoxParser_parse_block_node
  (NoxObject_parser_info* p);
/* -------------------------------------------- */

/*
- Função: NoxParser_skip_unclosed_block

- Objetivo:
Depois de registrar 'expected }', descarta o resto do
bloco órfão (else { ... }) até o '}' que sobrou.
Sem isso o diag reclama desse '}' como token solto.
*/
void NoxParser_skip_unclosed_block
  (NoxObject_parser_info* p);
/* -------------------------------------------- */