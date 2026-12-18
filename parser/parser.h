#pragma once

// parser.h

#include "parser_aux.h"
#include "parser_cond.h"

#include "../structures/ast_structures.h"
#include "../structures/structures.h"
#include "../error/error_registry.h"
#include "../error.h"
#include "../debug.h"
#include "../mem_logger.h"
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

/*
- Função: NoxParser_token_label

- Objetivo:
Gerar um rótulo seguro para o token nas mensagens
de erro. Nox_NEW_LINE e EOF não têm representação
visível: imprimir o lexema deles quebra a mensagem.
*/
static inline const char*
  NoxParser_token_label(
    const NoxObject_token* t,
    char* buf,
    size_t size
  ) {
  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
    "PARSER",
    "token_label",
    "type=%s | size=%zu\n",
    NoxDebug_token_type_name(
      (t != NULL) ? t->type : NOX_EOF_TOKEN
    ),
    size
  );
  if (t == NULL || buf == NULL || size == 0)
    { return "unknown token"; }

  if (t->type == NOX_NEW_LINE)
    { snprintf(buf, size, "end of line"); }
  else if (t->type == NOX_EOF_TOKEN)
    { snprintf(buf, size, "end of file"); }
  else
    { snprintf(buf, size, "'%.*s'", (int)t->length, t->start); }

  return buf;
}

/*
- Função: NoxParser_skip_unclosed_block

- Objetivo:
Depois de registrar 'expected }', descarta o resto do
bloco órfão (else { ... }) até o '}' que sobrou.
Sem isso o diag reclama desse '}' como token solto.
*/
static inline void
  NoxParser_skip_unclosed_block(NoxObject_parser_info* p) {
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
    !NoxParser_match(p, NOX_RBRACE, 0) &&
    !NoxParser_match(p, NOX_EOF_TOKEN, 0)
  ) { NoxParser_advance(p, 0); }

  if (NoxParser_match(p, NOX_RBRACE, 0))
    { NoxParser_advance(p, 0); }

  /*
  Para no Nox_NEW_LINE de propósito: o sync do parse_program
  reconhece ele e não engole a próxima instrução.
  */
}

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
      "token atual: %d | pos: %zu\n",
      current->type, p->pos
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

        /* consumes operator and identifier */
        NoxParser_advance(p, 2);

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
              "unexpected expression after '-'"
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

  is implemented at executor, so the 
  parser just skip it and mount the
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

static inline NoxObject_AST_node*
  NoxParser_parse_compound_assignment
  (NoxObject_parser_info* p) 
{ if (!NoxParser_is_info_valid(p))
    { return NULL; }

  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "PARSER",
    "parse_compound_assignment",
    "Iniciado\n"
  );

  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "PARSER",
    "parse_compound_assignment",
    "consuming identifier\n"
  );
  NoxObject_AST_node* key =
    NoxParser_parse_primary_ex(p, "identifier");

  if (key == NULL) 
    { NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "PARSER",
        "parse_compound_assignment",
        "error while consuming identifier\n"
      );
      return NULL; }

  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY | NOX_DEBUG_INFO,
    "PARSER",
    "parse_compound_assignment",
    "identifier=%s\n",
    NoxDebug_show_ast_type(key)
  );

  /*
  Compound assignments don't require explicit 
  type checking or declaration because it 
  doesn't declares anything

  It justs make a little check to create a error
  "cannot declare with operator '+='", for example
  */

  NoxParser_jump_newlines(p);

  /*
  'parse_program' can  identificate the sequence
  NOX_IDENTIFIER - NOX_PIPE and execute NoxParser_
  parse_assignment

  It already does an error for try of declaration
  with arithmetic assignment operator:
  "expected '=', found '*operator*'"
  */

  NoxObject_token* op =
    NoxParser_peek(p, 0);

  if (!NoxParser_is_assign_operator
      (op, 0, 1, 1, 1, 1, 1)) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_compound_assignment",
      "operador não é compatível com a função chamada\n"
    );

    NoxParser_ast_free(key);
    return NULL;
  }

  NoxParser_advance(p, 1); // consumes operator
  NoxParser_jump_newlines(p);

  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "PARSER",
    "parse_compound_assignment",
    "consumindo valor\n"
  );
  NoxObject_AST_node* value =
    NoxParser_parse_logical_or(p);

  if (value == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_compound_assignment",
      "falha ao consumir valor\n"
    );

    NoxParser_ast_free(key);
    return NULL; 
  }

  // AST operator identification
  Nox_ASTOperator ast_op;
  if (op->type == NOX_PLUS_ASSIGN)
    { ast_op = NOX_AST_PLUS; }
  else if (op->type == NOX_MINUS_ASSIGN)
    { ast_op = NOX_AST_MINUS; }
  else if (op->type == NOX_STAR_ASSIGN)
    { ast_op = NOX_AST_MULTIPLY; }
  else if (op->type == NOX_SLASH_ASSIGN)
    { ast_op = NOX_AST_DIVIDE; }
  else
    { ast_op = NOX_AST_MODULE; }

  // Structures creation
  // 1. Identifier
  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "PARSER",
    "parse_compound_assignment",
    "alocando identifier\n"
  );
  NoxObject_AST_node* identifier = (NoxObject_AST_node*) \
    NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));
  if (identifier == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_compound_assignment",
      "falha ao alocar identifier\n"
    );

    NoxParser_ast_free(key);
    NoxParser_ast_free(value);
    return NULL;
  }

  identifier->type = NOX_AST_IDENTIFIER;
  identifier->data.token = key->data.token;

  // 2. value - arithmetic expression
  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "PARSER",
    "parse_compound_assignment",
    "alocando valor\n"
  );
  NoxObject_AST_node* value_node = (NoxObject_AST_node*) \
    NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));

  if (value_node == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_compound_assignment",
      "falha ao alocar valor\n"
    );

    NoxParser_ast_free(key);
    NoxParser_ast_free(identifier);
    NoxParser_ast_free(value);
    return NULL; 
  }

  value_node->type = NOX_AST_BINARY;

  value_node->data.binary.left = identifier;
  value_node->data.binary.right = value;
  value_node->data.binary.op_token = op;
  value_node->data.binary.op = ast_op;


  // 3. Main node
  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "PARSER",
    "parse_compound_assignment",
    "alocando node\n"
  );
  NoxObject_AST_node* node = (NoxObject_AST_node*) \
    NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));

  if (node == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_compound_assignment",
      "falha ao alocar node\n"
    );

    NoxParser_ast_free(key);

    NoxParser_ast_free(identifier);
    NoxParser_ast_free(value_node);
    NoxParser_ast_free(value);
    return NULL; 
  }

  node->type = NOX_AST_ASSIGNMENT;

  node->data.assignment.identifier = key;
  node->data.assignment.value = value_node;

  node->data.assignment.explicit_type 
    = NOX_BOOL_FALSE;
  node->data.assignment.type = NOX_NONE_VALUE;

  return node;
}

/*
- Função: NoxParser_parse_statement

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
static inline NoxObject_AST_node*
  NoxParser_parse_statement(NoxObject_parser_info* p) 
{ if (!NoxParser_is_info_valid(p))
    { return NULL; }

  if (
    NoxParser_match(p, NOX_IDENTIFIER, 0) &&
    NoxParser_is_assign_operator(
      NoxParser_peek(p, 1),
      0, 1, 1, 1, 1, 1
    )
  ) {
    NOX_DEBUG_LOG(NOX_DEBUG_INFO,
      "PARSER",
      "parse_statement",
      "operação de atribuição composta detectada\n"
    );

    NOX_DEBUG_LOG(
      NOX_DEBUG_TRACE,
      "PARSER",
      "parse_statement",
      "iniciando 'parse_compound_assignment'\n"
    );

    return NoxParser_parse_compound_assignment(p);
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "PARSER",
    "parse_statement",
    "consuming identifier\n"
  );
  NoxObject_AST_node* identifier =
    NoxParser_parse_primary_ex(p, "identifier");

  if (identifier == NULL) 
    { NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "PARSER",
        "parse_statement",
        "error while consuming identifier\n"
      );
      return NULL; }

  const NoxObject_token* debug_identifier_token =
      NoxParser_peek(p, -1);
  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY | NOX_DEBUG_INFO,
    "PARSER",
    "parse_statement",
    "identifier=%s | token=%s\n",
    NoxDebug_show_ast_type(identifier),
    NoxDebug_show_token(debug_identifier_token)
  );

  NoxParser_jump_newlines(p);

  /*
  Verifica se o tipo é explícito
  Se sim: guarda
  Se não: continua
  */
  Nox_ValueType decl_type = NOX_NONE_VALUE;
  Nox_BooleanType explicit_t = 
      NOX_BOOL_FALSE;
  if (NoxParser_match(p, NOX_PIPE, 0)) {
    explicit_t = NOX_BOOL_TRUE;
    const NoxObject_token* t =
      NoxParser_advance(p, 1);

    if (t == NULL)
      { NoxParser_ast_free(identifier);
        return NULL; }

    if (t->type == NOX_LITERAL &&
        t->literal_type == NOX_VALUE_NULL_LITERAL) {
      NoxObject_error* e =
        NoxParser_create_error(
          p, NULL,
          NOX_ERROR,
          NOX_ERROR_SEMANTIC,
          t->line,
          t->column,
          t->column + t->length,
          "cannot declare a variable with fixed type 'null'"
        );

      NoxError_free(e);
      NoxParser_ast_free(identifier);
      return NULL;
    }

    NoxParser_jump_newlines(p);

    if (!NoxParser_expect(
      p, 
      NOX_IDENTIFIER, 
      "invalid type '%.*s'",
      t->length, t->start))
    { NoxParser_ast_free(identifier); 
      return NULL; }
    char* key = (char*)NOX_MEM_ALLOC(t->length + 1);
    if (key == NULL)
      { NoxParser_ast_free(identifier); return NULL; }

    memcpy(key, t->start, t->length);
    key[t->length] = '\0';
    if (
      t->length == 3 &&
      strcmp(key, "int") == 0
    ) {
      decl_type = NOX_INT_VALUE;
    }
    else if (
      t->length == 5 &&
      strcmp(key, "float") == 0
    ) {
      decl_type = NOX_FLOAT_VALUE;
    }
    else if (
      t->length == 3 &&
      strcmp(key, "str") == 0
    ) {
      decl_type = NOX_STRING_VALUE;
    }
    else if (
      t->length == 4 &&
      strcmp(key, "null") == 0
    ) {
      decl_type = NOX_NULL_VALUE;
    }
    else if (
      t->length == 4 && 
      strcmp(key, "bool") == 0
    ) {
      decl_type = NOX_BOOL_VALUE;
    }
    else {
      NoxObject_error* e =
        NoxParser_create_error(
          p, NULL,
          NOX_ERROR,
          NOX_ERROR_TYPE,
          t->line,
          t->column,
          t->column + t->length,
          "unknown type '%s'",
          key
        );

      NoxError_free(e);
      NoxParser_ast_free(identifier);
      NOX_MEM_FREE(key);
      return NULL;
    }

    NOX_MEM_FREE(key);
    NoxParser_advance(p, 1);

    NoxParser_jump_newlines(p);

    if (!NoxParser_expect(
      p,
      NOX_PIPE,
      "expected '|'"
    )) { NoxParser_ast_free(identifier); return NULL; }
    else {
      NoxParser_advance(p, 1);
    }
  }

  NoxParser_jump_newlines(p);

  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "PARSER",
    "parser_statement",
    "identifier consumed\n"
  );


  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
    "PARSER",
    "parse_statement",
    "consuming assign\n"
  );
  if (!NoxParser_match(p,NOX_ASSIGN, 0)) {
    NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "PARSER",
        "parse_statement",
        "error while consuming '='\n"
      );

    const NoxObject_token* t =
      NoxParser_peek(p, 0);

    char buffer[32];
    NoxParser_token_label(t, buffer, sizeof(buffer));

    NoxError_free(
      NoxParser_create_error(
        p, NULL,
        NOX_ERROR,
        NOX_ERROR_SYNTAX,
        t->line,
        t->column,
        t->column + t->length,
        "expected '=', found %s",
        buffer
      )
    );

    NoxParser_ast_free(identifier);
    return NULL;
  }
  NoxParser_advance(p, 1);
  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "PARSER",
    "parse_statement",
    "assign ('=') consumed\n"
  );
  

  NoxParser_jump_newlines(p);

  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "PARSER",
    "parse_statement",
    "consuming value\n"
  );
  NoxObject_AST_node* value =
    NoxParser_parse_logical_or(p);
  if (value == NULL) {
    NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "PARSER",
        "parse_statement",
        "error while consuming value\n"
      );
    NoxParser_ast_free(identifier);
    return NULL;
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "PARSER",
    "parser_statement",
    "value consumed\n"
  );

  /*
  ex: x = 10;
            ^ 
  useless token; can use \n by the way.
  emits a warning and doesn't return
  */
  if (
    NoxParser_match(p, NOX_SEMICOLON, 0) &&
    (
      NoxParser_match(p, NOX_NEW_LINE, 1) ||
      NoxParser_match(p, NOX_RBRACE, 1) ||
      NoxParser_match(p, NOX_EOF_TOKEN, 1)
    )
  ) {
    NoxObject_token* t =
      NoxParser_peek(p, 0); // ';'

    int col_end = t->column + t->length;
    int i = 1;
    while (NoxParser_match(p, NOX_SEMICOLON, i)) 
      { col_end++; i++; }

    if (t != NULL) {
      NoxError_free(
        NoxParser_create_error(
          p, NULL,
          NOX_WARNING,
          NOX_ERROR_WARNING,
          t->line,
          t->column,
          col_end,
          "unnecessary semicolon; %s instead",
          (NoxParser_match(p, NOX_NEW_LINE, 1))
          ? "use newline"
          : "remove it"
        )
      );
    }
  }

  else if (
    !NoxParser_match(p, NOX_NEW_LINE, 0) &&
    !NoxParser_match(p, NOX_EOF_TOKEN, 0) &&
    !NoxParser_match(p, NOX_SEMICOLON, 0) &&
    !NoxParser_match(p, NOX_RBRACE, 0)
  ) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_statement",
      "unexpected token"
    );

    if (p->errors != NULL && p->errors->registry != NULL)
    {
      NoxObject_token* t =
        NoxParser_peek(p, 0);

      if (t != NULL) {
        char label[64];
        NoxParser_token_label(t, label, sizeof(label));

        /*
        Um único erro, criado direto: passar uma mensagem
        já pronta como 'format' de expect reinterpreta '%'
        do lexema como especificador.
        */
        NoxObject_error* e =
          NoxParser_create_error(
            p, NULL,
            NOX_ERROR,
            NOX_ERROR_SYNTAX,
            (int)t->line,
            (int)t->column,
            (int)(t->column + t->length),
            "expected end of statement, found %s",
            label
          );
        if (e != NULL)
          { NoxError_free(e); }
      }
    }

    NoxParser_ast_free(identifier);
    NoxParser_ast_free(value);
    return NULL;
  }

  NoxObject_AST_node* node = (NoxObject_AST_node*) \
    NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));
  if (node == NULL) {
    NoxParser_ast_free(identifier);
    NoxParser_ast_free(value);
    return NULL; 
  }

  node->type = NOX_AST_ASSIGNMENT;
  node->data.assignment.identifier = identifier;
  node->data.assignment.value = value;

  node->data.assignment.explicit_type = explicit_t;
  node->data.assignment.type = decl_type;
  return node;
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
      NoxParser_match(p, NOX_IDENTIFIER, 0) &&
      (
        NoxParser_is_assign_operator(
          NoxParser_peek(p, 1),
          1, 1, 1, 1, 1, 1
        ) ||
        NoxParser_match(p, NOX_PIPE, 1)
      )
    ) { 
      NOX_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "PARSER",
        "parse_program",
        "iniciando 'parse_statement'\n"
      );
      node = NoxParser_parse_statement(p); 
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