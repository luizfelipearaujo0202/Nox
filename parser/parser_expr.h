#pragma once

#include "parser_aux.h"

#include "../structures/structures.h"
#include "../structures/ast_structures.h"

#include "../aux_files/globals.h"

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
static inline NoxObject_AST_node*
  NoxParser_parse_factor(NoxObject_parser_info* p) {
    if (!NoxParser_is_info_valid(p))
      { return NULL; }

    NOX_DEBUG_LOG(NOX_DEBUG_INFO,
      "PARSER",
      "parse_factor",
      "pos=%zu | count=%zu\n",
      p->pos, p->count
    );

    NoxObject_AST_node* left = NoxParser_get_left_node(p);
    if (left == NULL) 
      { NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "PARSER",
          "parse_factor",
          "'left' is null\n"
        );
        return NULL; }

    NoxObject_token* current = NoxParser_peek(p, 0);
    if (current == NULL)
      { return left; }

    NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
      "PARSER",
      "parse_factor",
      "left=%s | token=%s | literal=%s\n",
      NoxDebug_show_ast_type(left),
      NoxDebug_show_token(current),
      NoxDebug_show_token_type(current)
    );

    while(NoxParser_is_operator(current, 0, 0, 1, 1, 1)) {
      Nox_ASTOperator op;
      if (NoxParser_is_operator(current, 0, 0, 1, 0, 0))
      { op = NOX_AST_MULTIPLY; }
      else if (
        NoxParser_is_operator(current, 0, 0, 0, 1, 0)
      )
      { op = NOX_AST_DIVIDE; }
      else {op = NOX_AST_MODULE;}

      NoxObject_token* op_token = current;
      NOX_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "PARSER",
        "parse_factor",
        "current=%s | token=%s | literal=%s\n",
        (current == NULL) ? "NULL" : "ok",
        NoxDebug_show_token(current),
        NoxDebug_show_token_type(current)
      );

      NOX_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "PARSER",
        "parse_factor",
        "op_token=%s",
        (op_token == NULL) ? "NULL" : "ok"
      );

      if (op_token != NULL) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_VERIFY,
          "","",
          " | start=%s | line=%zu | c_st=%zu | len=%zu",
          op_token->start == NULL ? "NULL" : "ok",
          op_token->line,
          op_token->column,
          op_token->length
        );
      }
      NOX_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "", "", "\n"
      );

      NoxParser_advance(p, 0);

      NoxObject_AST_node* right = NoxParser_get_right_node(p);
      if (right == NULL)
        { NoxParser_ast_free(left);
          NOX_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "PARSER",
            "parse_factor",
            "'right' is null\n"
          );
          return NULL; }

      NoxObject_AST_node* node = 
        (NoxObject_AST_node*)NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));
      if (node == NULL) 
        { NoxParser_ast_free(left);
          NoxParser_ast_free(right);
          return NULL; }

      node->type = NOX_AST_BINARY;
      node->data.binary.left = left;
      node->data.binary.op = op;
      node->data.binary.op_token = op_token;
      node->data.binary.right = right;

      left = node;
      current = NoxParser_peek(p, 0);
    }

    return left;
  }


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
static inline NoxObject_AST_node*
  NoxParser_parse_expression(NoxObject_parser_info* p) {
    if (!NoxParser_is_info_valid(p))
      { return NULL; }

    NOX_DEBUG_LOG(NOX_DEBUG_INFO,
      "PARSER",
      "parse_expression",
      "pos=%zu | count=%zu\n",
      p->pos, p->count
    );

    NoxObject_AST_node* left = NoxParser_parse_factor(p);
    if (left == NULL) 
      { NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "PARSER",
          "parse_expression",
          "'left' is null\n"
        );
        return NULL; }

    NoxObject_token* current = NoxParser_peek(p, 0);
    if (current == NULL)
      { return left; }

    NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
      "PARSER",
      "parse_expression",
      "left=%s | token=%s | literal=%s\n",
      NoxDebug_show_ast_type(left),
      NoxDebug_show_token(current),
      NoxDebug_show_token_type(current)
    );

    while(NoxParser_is_operator(current, 1, 1, 0, 0, 0)) {
      Nox_ASTOperator op;
      if (!NoxParser_get_ast_operator(p, &op)) 
        { NoxParser_ast_free(left);
          return NULL; }

      NoxParser_advance(p, 0);

      NoxObject_token* op_token = current;
      NOX_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "PARSER",
        "parse_expression",
        "current=%s | token=%s | literal=%s\n",
        (current == NULL) ? "NULL" : "ok",
        NoxDebug_show_token(current),
        NoxDebug_show_token_type(current)
      );

      NOX_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "PARSER",
        "parse_expression",
        "op_token=%s",
        (op_token == NULL) ? "NULL" : "ok"
      );

      if (op_token != NULL) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_VERIFY,
          "","",
          " | start=%s | line=%zu | c_st=%zu | len=%zu",
          op_token->start == NULL ? "NULL" : "ok",
          op_token->line,
          op_token->column,
          op_token->length
        );
      }

      NOX_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "", "", "\n"
      );

      NoxObject_AST_node* right = NoxParser_parse_factor(p);
      if (right == NULL)
        { NoxParser_ast_free(left);
          NOX_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "PARSER",
            "parse_expression",
            "'right' is null\n"
          );
          return NULL; }

      NoxObject_AST_node* node = 
        (NoxObject_AST_node*)NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));
      if (node == NULL) 
        { NoxParser_ast_free(left);
          NoxParser_ast_free(right);
          return NULL; }

      node->type = NOX_AST_BINARY;
      node->data.binary.left = left;
      node->data.binary.op = op;
      node->data.binary.op_token = op_token;
      node->data.binary.right = right;

      left = node;
      current = NoxParser_peek(p, 0);
    }
    return left;
  }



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
static inline NoxObject_AST_node*
  NoxParser_parse_incdec
  (NoxObject_parser_info* p) 
{
  if (!NoxParser_is_info_valid(p))
    { return NULL; }

  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "PARSER",
    "parse_incdec",
    "iniciado\n"
  );

  NoxObject_token* curr =
    NoxParser_peek(p, 0);
  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY | NOX_DEBUG_INFO,
    "PARSER",
    "parse_incdec",
    "Token: '%s' | Texto: '%.*s' | Pos: %zu\n",
    NoxDebug_show_token_type(curr),
    (int)curr->length, curr->start,
    p->pos
  );

  // === TEMP FLAGS FOR ADJUSTMENTS ===
  Nox_BooleanType incdec_after = 
    NOX_BOOL_FALSE;

  Nox_BooleanType has_incdec =
    NOX_BOOL_FALSE;

  if (NoxParser_match(p, NOX_IDENTIFIER, 0)) 
    { incdec_after = NOX_BOOL_TRUE; }
  else if (
    !NoxParser_match(p, NOX_INCREMENT, 0) &&
    !NoxParser_match(p, NOX_DECREMENT, 0)
  ) { // Current expression doesn't have increment
      // or decrement token
      return NULL; }
  else
    { has_incdec = NOX_BOOL_TRUE; }

  if (
    incdec_after &&
    (
      NoxParser_match(p, NOX_INCREMENT, 1) ||
      NoxParser_match(p, NOX_DECREMENT, 1)
    )
  ) { has_incdec = NOX_BOOL_TRUE; }

  // Default values for the temp flags are false,
  // so it doesn't need a special if case
  // ===== ======

  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
    "PARSER",
    "parse_incdec",
    "has_incdec: %s | incdec_after: %s\n",
    (has_incdec) ? "true" : "false",
    (incdec_after) ? "true" : "false"
  );

  // inc/dec exists but identifier
  // doesn't exists -> error
  if (
    has_incdec &&
    (
      !NoxParser_match(p, NOX_IDENTIFIER, 0) &&
      !NoxParser_match(p, NOX_IDENTIFIER, 1)
    )
  ) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_incdec",
      "inc/dec sem identificador -> erro\n"
    );
    NoxError_free(
      NoxParser_create_error(
        p, NULL,
        NOX_ERROR,
        NOX_ERROR_SYNTAX,
        curr->line,
        curr->column,
        curr->column + curr->length,
        "expected identifier before/after expression"
      )
    );
    return NULL;
  }

  if (!has_incdec) {
    // Log of 'has_incdec' created previously
    // just returns
    return NULL;
  }

  /*
  The type error like:
  x = "a"
  x++
  TypeError: [...]
  2 | x++
       ^^

  is implemented at semantic analyzer, so 
  the parser just skip it and mount the
  node correctly
  */

  // Collects '++' or '--'
  // flag 'has_incdec' already confirms
  // the existence of the operation
  NoxObject_token* operation =
    (incdec_after)
      ? NoxParser_peek(p, 1)
      : NoxParser_peek(p, 0);

  // Modifies 'curr' to token of identifier
  if (!incdec_after)
  { curr = NoxParser_peek(p, 1); }
  // Doesn't uses 'else' because it already
  // is the identifier

  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "PARSER",
    "parse_incdec",
    "criando estruturas principais\n"
  );

  // Now it can create a binary node to increment/decrement
  static NoxObject_token one_token =
    {
      .type = NOX_LITERAL,
      .literal_type = NOX_VALUE_INT_LITERAL,
      .start = "1",
      .length = 1
    };

  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
    "PARSER",
    "parse_incdec",
    "\ncriação: token OK"
  );

  NoxObject_AST_node* one = (NoxObject_AST_node*)
    NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));

  if (one == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_incdec",
      "falha ao alocar 'one'\n"
    );
    return NULL;
  }

  one->type = NOX_AST_LITERAL;
  one->data.token = &one_token;

  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
    "", "",
    "|one OK"
  );

  NoxObject_AST_node* ident_bin = (NoxObject_AST_node*)
    NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));

  if (ident_bin == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_incdec",
      "falha ao alocar 'ident'\n"
    );
    NoxParser_ast_free(one);
    return NULL;
  }

  ident_bin->type = NOX_AST_IDENTIFIER;
  ident_bin->data.token = curr;

  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
    "", "",
    "|ident_bin OK"
  );

  NoxObject_AST_node* ident_attr = (NoxObject_AST_node*)
    NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));

  if (ident_attr == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_incdec",
      "falha ao alocar 'ident'\n"
    );
    NoxParser_ast_free(one);
    NoxParser_ast_free(ident_bin);
    return NULL;
  }

  ident_attr->type = NOX_AST_IDENTIFIER;
  ident_attr->data.token = curr;

  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
    "", "",
    "|ident_attr OK"
  );

  NoxObject_AST_node* bin = (NoxObject_AST_node*)
    NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));
  if (bin == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_incdec",
      "falha ao alocar 'bin'\n"
    );

    NoxParser_ast_free(one);
    NoxParser_ast_free(ident_bin);
    NoxParser_ast_free(ident_attr);
    return NULL;
  }

  bin->type = NOX_AST_BINARY;
  bin->data.binary.left = ident_bin;
  bin->data.binary.op_token = operation;
  bin->data.binary.op = 
    (operation->type == NOX_INCREMENT) 
    ? NOX_AST_PLUS : NOX_AST_MINUS;
  bin->data.binary.right = one;

  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
    "", "",
    "|bin OK\n"
  );

  NoxObject_AST_node* node = (NoxObject_AST_node*)
    NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));

  if (node == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_incdec",
      "falha ao alocar 'node'\n"
    );

    NoxParser_ast_free(one);
    NoxParser_ast_free(ident_bin);
    NoxParser_ast_free(ident_attr);
    NoxParser_ast_free(bin);
    return NULL;
  }

  node->type = NOX_AST_ASSIGNMENT;

  node->data.assignment.identifier = ident_attr;
  node->data.assignment.value = bin;

  node->data.assignment.explicit_type = NOX_BOOL_FALSE;
  node->data.assignment.type = NOX_NONE_VALUE;

  node->data.assignment.is_constant = NOX_BOOL_FALSE;
  node->data.assignment.is_declaration = NOX_BOOL_FALSE;

  // Consumes identifier and inc/dec
  NoxParser_advance(p, 2);

  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
    "PARSER",
    "parse_incdec",
    "----- NODE VERIFY (needs 'draw' flag at debug) -----\n"
  );
  NoxDebug_show_ast(node);
  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
    "PARSER",
    "parse_incdec",
    "-----------------------\n"
  );

  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "PARSER",
    "parse_incdec",
    "finalizado\n"
  );
  return node;
}