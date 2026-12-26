#pragma once

#include "parser_aux.h"

#include "../structures/structures.h"
#include "../structures/ast_structures.h"

#include "../aux_files/globals.h"

static inline NoxObject_AST_node*
  NoxParser_parse_expression(NoxObject_parser_info* p);

static inline void
  NoxParser_skip_unclosed_block(NoxObject_parser_info* p);

static inline NoxObject_AST_node*
  NoxParser_parse_assignment(NoxObject_parser_info* p);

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
static inline NoxObject_AST_node*                                                                                           
  NoxParser_parse_comparison(NoxObject_parser_info* p)                                                                           
  {
    if (!NoxParser_is_info_valid(p))
      { return NULL; }

    NOX_DEBUG_LOG(
      NOX_DEBUG_TRACE,
      "PARSER",
      "parse_comparison",
      "iniciado\n"
    );

    NOX_DEBUG_LOG(
      NOX_DEBUG_TRACE,
      "PARSER",
      "parse_comparison",
      "coletando 'left'\n"
    );

    NoxObject_AST_node* left = NoxParser_parse_expression(p);

    NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
      "PARSER",
      "parse_comparison",
      "left=%s | token=%s\n",
      NoxDebug_show_ast_type(left),
      NoxDebug_show_token(NoxAST_get_first_token(left))
    );

    if (left == NULL) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "PARSER",
        "parse_comparison",
        "erro ao coletar 'left'\n"
      );
      return NULL;
    }

    NoxObject_token* current = NoxParser_peek(p, 0);                                                                    
    if (current == NULL) return left;

    NOX_DEBUG_LOG(
      NOX_DEBUG_TRACE,
      "PARSER",
      "parse_comparison",
      "'current' obtido\n"
    );

    NOX_DEBUG_LOG(NOX_DEBUG_VERIFY | NOX_DEBUG_INFO,
      "PARSER",
      "parse_comparison",
      "'current->type': %s\n",
      NoxDebug_show_token_type(current)
    );

    // Safe field to block (ex) "x == y == 20".
    Nox_BooleanType comparison_seen =
      NOX_BOOL_FALSE;

    while (                                                                                                            
      current->type == NOX_EQUAL ||                                                                                     
      current->type == NOX_NOT_EQUAL ||
      current->type == NOX_LESS ||
      current->type == NOX_GREATER ||
      current->type == NOX_LESS_EQUAL ||
      current->type == NOX_GREATER_EQUAL
    ) {
      Nox_ASTOperator op = NOX_AST_EQUAL; /* default seguro */
      switch (current->type) {                                                                                      
        case NOX_EQUAL:         op = NOX_AST_EQUAL; break;
        case NOX_NOT_EQUAL:     op = NOX_AST_NOT_EQUAL; break;
        case NOX_LESS:          op = NOX_AST_LESS; break;                                                                  
        case NOX_GREATER:       op = NOX_AST_GREATER; break;                                                               
        case NOX_LESS_EQUAL:    op = NOX_AST_LESS_EQUAL; break;                                                            
        case NOX_GREATER_EQUAL: op = NOX_AST_GREATER_EQUAL; break;                                                         
          default: break;                                                                                            
      }                                                                                                              

      NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
        "PARSER",
        "parse_comparison / while: logic operands",
        "operador: %s (%s) | left: %s\n",
        NoxDebug_show_logical_symbol(current),
        NoxDebug_token_type_name(current->type),
        NoxDebug_show_ast_type(left)
      );

      NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
        "PARSER",
        "parse_comparison / while: logic operands",
        "comparison_seen = %s\n",
        (comparison_seen) ?  "true" : "false"
      );

      if (comparison_seen) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "PARSER",
          "parse_comparison / while: logic operands",
          "multiplas comparações detectadas: erro\n"
        );

        NOX_DEBUG_LOG(
          NOX_DEBUG_TRACE,
          "PARSER",
          "parse_comparison / while: logic operands",
          "criando nota\n"
        );

        NoxObject_error_note* note = NoxError_create_note(
          "use logical operators to combine comparisons",
          -1, -1, 0
        );

        if (note == NULL) {
          NOX_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "PARSER",
            "parse_comparison / while: logic operands",
            "erro ao criar nota\n"
          );
        }

        NoxError_free(
          NoxParser_create_error(
            p, note,
            NOX_ERROR,
            NOX_ERROR_SYNTAX,
            current->line,
            current->column,
            current->column + current->length,
            "chained comparisons are not supported"
          )
        );

        NoxParser_ast_free(left);

        return NULL;
      }

      NoxParser_advance(p, 0);

      NOX_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "PARSER",
        "parse_comparison / while: logic operands",
        "coletando 'right'\n"
      );
      NoxObject_AST_node* right = NoxParser_parse_expression(p);
      if (right == NULL) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "PARSER",
          "parse_comparison / while: logic operands",
          "falha ao coletar 'right'\n"
        );
        NoxParser_ast_free(left);
        return NULL;
      }

      NOX_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "PARSER",
        "parse_comparison / while: logic operands",
        "alocando 'node'\n"
      );
      NoxObject_AST_node* node = (NoxObject_AST_node*)
        NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));
      if (node == NULL) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "PARSER",
          "parse_comparison / while: logic operands",
          "falha ao alocar 'node'\n"
        );
        NoxParser_ast_free(left);
        NoxParser_ast_free(right);
        return NULL;
      }
      node->type = NOX_AST_BINARY;
      node->data.binary.left = left;
      node->data.binary.op_token = current;
      node->data.binary.op = op;
      node->data.binary.right = right;

      NOX_DEBUG_LOG(NOX_DEBUG_VERIFY | NOX_DEBUG_INFO,
        "PARSER",
        "parse_comparison / while: logic operands",
        "no binario: %s | op=%s | left=%s | right=%s\n",
        NoxDebug_show_ast_type(node),
        NoxDebug_show_ast_operator(op),
        NoxDebug_show_ast_type(left),
        NoxDebug_show_ast_type(right)
      );

      left = node;

      // Mark 'comparison_seen' as true
      comparison_seen = NOX_BOOL_TRUE;

      NOX_DEBUG_LOG(
        NOX_DEBUG_TRACE,
        "PARSER",
        "parse_comparison / while: logic operands",
        "'node' adicionado à 'left'\n"
      );
      current = NoxParser_peek(p, 0);
    }

    NOX_DEBUG_LOG(
      NOX_DEBUG_TRACE,
      "PARSER",
      "parse_comparison",
      "finalizado\n"
    );
    return left;
  }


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

6. Se o filho já for NOX_AST_UNARY com operand NOX_AST_NOT,
   registra WARNING de dupla negação.

7. Preenche o nó com data.token = token NOT,
   data.unary.operation = filho e
   data.unary.operand = NOX_AST_NOT.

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
static inline NoxObject_AST_node*
  NoxParser_parse_unary
    (NoxObject_parser_info* p)
{
  if (!NoxParser_is_info_valid(p))
    { return NULL; }

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_unary",
    "iniciado\n"
  );

  int k = -1;
  NoxObject_token* t = NULL;
  while (1) {
    t = NoxParser_peek(p, k);

    if (t == NULL) break;
    if (t->type == NOX_LPAREN) {
      k -= 1;
      continue;
    }
    break;
  }

  int came_from_not = (t != NULL && t->type == NOX_NOT);

  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
    "PARSER",
    "parse_unary",
    "token=%s | tipo=%s | came_from_not=%d\n",
    NoxDebug_show_token(t),
    NoxDebug_token_type_name(
      (t != NULL) ? t->type : NOX_EOF_TOKEN
    ),
    came_from_not
  );

  if (!NoxParser_match(p, NOX_NOT, 0)) {
    return NoxParser_parse_comparison(p);
  }

  NoxObject_token* not_token =
      NoxParser_peek(p, 0);

  if (NoxParser_advance(p, 1) == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_unary",
      "falha ao avançar após 'not'\n"
    );
    NoxError_free(
      NoxParser_create_error(
        p, NULL,
        NOX_ERROR,
        NOX_ERROR_SYNTAX,
        not_token->line,
        not_token->column,
        not_token->column + not_token->length,
        "expected expression after \"not\""
      )
    );
    return NULL;
  }

  NoxObject_AST_node* node = (NoxObject_AST_node*)
      NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));

  if (node == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_unary",
      "falha ao alocar node\n"
    );

    return NULL;
  }

  const char* operators[6] = {
    "==",
    "!=",
    ">",
    "<=",
    "<",
    ">="
  };

  NoxObject_AST_node* child = 
    NoxParser_parse_unary(p);

  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
    "PARSER",
    "parse_unary",
    "child=%s | token=%s\n",
    NoxDebug_show_ast_type(child),
    NoxDebug_show_token(NoxAST_get_first_token(child))
  );

  if (child == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_unary",
      "child = NULL\n"
    );
    NoxParser_ast_free(node);
    return NULL;
  }
  int index = -1;

  if (child->type == NOX_AST_BINARY) {
    Nox_ASTOperator op =
      child->data.binary.op;
    if (
      op == NOX_AST_EQUAL ||
      op == NOX_AST_NOT_EQUAL ||
      op == NOX_AST_GREATER ||
      op == NOX_AST_GREATER_EQUAL ||
      op == NOX_AST_LESS ||
      op == NOX_AST_LESS_EQUAL
    ) {
      switch (op) {
        case NOX_AST_EQUAL:
          { index = 0; } break;
        case NOX_AST_NOT_EQUAL:
          { index = 1; } break;
        case NOX_AST_GREATER:
          { index = 2; } break;
        case NOX_AST_LESS_EQUAL:
          { index = 3; } break;
        case NOX_AST_LESS:
          { index = 4; } break;
        case NOX_AST_GREATER_EQUAL:
          { index = 5; } break;
        default:
          { index = -1; } break;
      }
    }

    if (!came_from_not &&
        index != -1) {
      NoxError_free(
        NoxParser_create_error(
          p, NULL,
          NOX_WARNING,
          NOX_ERROR_WARNING,
          not_token->line,
          not_token->column,
          not_token->column + not_token->length,
          "expression is redundant; did you mean \"%s\"?",
          operators[index ^ 1]
        )
      );
    }
  }

  if (child->type == NOX_AST_UNARY &&
      child->data.unary.operand == NOX_AST_NOT) {
    NoxError_free(
      NoxParser_create_error(
        p, NULL,
        NOX_WARNING,
        NOX_ERROR_WARNING,
        not_token->line,
        not_token->column,
        not_token->column + not_token->length,
        "double negation; use the operand directly"
      )
    );
  }

  node->type = NOX_AST_UNARY;
  node->data.token = not_token;

  node->data.unary.operation = child;
  node->data.unary.token = node->data.token;

  node->data.unary.operand = NOX_AST_NOT;

  return node;
}

/*
- Função: NoxParser_parse_logical_and

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Analisar expressões com o operador 'and', montando
nós NOX_AST_BINARY com NOX_AST_AND.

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
   - aloca nó NOX_AST_BINARY (left, NOX_AST_AND, right);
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
static inline NoxObject_AST_node*
  NoxParser_parse_logical_and
    (NoxObject_parser_info* p)
{
  if (!NoxParser_is_info_valid(p))
    { return NULL;}

  NOX_DEBUG_LOG(NOX_DEBUG_TRACE,
    "PARSER",
    "parse_logical_and",
    "iniciado\n"
  );

  NOX_DEBUG_LOG(NOX_DEBUG_TRACE,
    "PARSER",
    "parse_logical_and",
    "coletando 'left'\n"
  );
  NoxObject_AST_node* left = 
    NoxParser_parse_unary(p);

  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
    "PARSER",
    "parse_logical_and",
    "left=%s | token=%s\n",
    NoxDebug_show_ast_type(left),
    NoxDebug_show_token(NoxAST_get_first_token(left))
  );

  if (left == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_logical_and",
      "erro ao coletar 'left'\n"
    );
    return NULL;
  }

  NoxObject_AST_node* node = NULL;
  NoxObject_token* curr = NoxParser_peek(p, 0);
  if (curr == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_logical_and",
      "current = NULL\n"
    );
    NoxParser_ast_free(left);
    return NULL;
  }

  while (curr->type == NOX_AND) {
    NoxObject_token* op_token = curr;
    curr = NoxParser_advance(p, 0); // consome 'and'

    NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
      "PARSER",
      "parse_logical_and / while",
      "current: %s\n",
      NoxDebug_show_token(curr)
    );

    NOX_DEBUG_LOG(NOX_DEBUG_TRACE,
      "PARSER",
      "parse_logical_and / while",
      "coletando 'right'\n"
    );
    NoxObject_AST_node* right = NoxParser_parse_unary(p);

    NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
      "PARSER",
      "parse_logical_and / while",
      "right=%s | op=NOX_AST_AND | left=%s\n",
      NoxDebug_show_ast_type(right),
      NoxDebug_show_ast_type(left)
    );

    if (right == NULL)
      { NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "PARSER",
          "parse_logical_and / while",
          "'right' = NULL\n"
        );
        NoxParser_ast_free(left);
        return NULL; }

    Nox_ASTOperator op = NOX_AST_AND;

    NOX_DEBUG_LOG(NOX_DEBUG_INFO,
      "PARSER",
      "parse_logical_and / while",
      "alocando 'node'\n"
    );
    node = (NoxObject_AST_node*)
      NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));
    if (node == NULL) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "PARSER",
        "parse_logical_and / while",
        "falha na alocação de 'node'\n"
      );
      NoxParser_ast_free(left);
      NoxParser_ast_free(right);
      return NULL;
    }

    node->type = NOX_AST_BINARY;
    node->data.binary.left = left;
    node->data.binary.op_token = op_token;
    node->data.binary.op = op;
    node->data.binary.right = right;

    NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
      "PARSER",
      "parse_logical_and / while",
      "'node' adicionado à 'left'\n"
    );
    left = node;
    curr = NoxParser_peek(p, 0);
  }

  NOX_DEBUG_LOG(NOX_DEBUG_TRACE,
    "PARSER",
    "parse_logical_and",
    "finalizado\n"
  );
  return left;
}

/*
- Função: NoxParser_parse_logical_or

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Analisar expressões com o operador 'or', montando
nós NOX_AST_BINARY com NOX_AST_OR. É o nível mais externo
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
   - aloca nó NOX_AST_BINARY (left, NOX_AST_OR, right);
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
static inline NoxObject_AST_node*
  NoxParser_parse_logical_or
    (NoxObject_parser_info* p)
{
  if (!NoxParser_is_info_valid(p))
    { return NULL; }

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_logical_or",
    "iniciado\n"
  );

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_logical_or",
    "coletando 'left'\n"
  );
  NoxObject_AST_node* left = 
    NoxParser_parse_logical_and(p);

  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
    "PARSER",
    "parse_logical_or",
    "left=%s | token=%s\n",
    NoxDebug_show_ast_type(left),
    NoxDebug_show_token(NoxAST_get_first_token(left))
  );

  if (left == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_logical_or",
      "erro ao coletar 'left'\n"
    );
    return NULL;
  }

  NoxObject_token* curr = NoxParser_peek(p, 0);
  if (curr == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_logical_or",
      "current = NULL\n"
    );
    NoxParser_ast_free(left);
    return NULL;
  }

  while (curr->type == NOX_OR) {
    NoxObject_token* op_token = curr;
    curr = NoxParser_advance(p, 0); // consome 'or'

    NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
      "PARSER",
      "parse_logical_or / while",
      "current: %s\n",
      NoxDebug_show_token(curr)
    );

    NOX_DEBUG_LOG(NOX_DEBUG_TRACE,
      "PARSER",
      "parse_logical_or / while",
      "coletando 'right'\n"
    );
    NoxObject_AST_node* right = NoxParser_parse_logical_and(p);

    NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
      "PARSER",
      "parse_logical_or / while",
      "right=%s | op=NOX_AST_OR | left=%s\n",
      NoxDebug_show_ast_type(right),
      NoxDebug_show_ast_type(left)
    );

    if (right == NULL)
      { NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "PARSER",
          "parse_logical_or / while",
          "'right' = NULL\n"
        );
        NoxParser_ast_free(left);
        return NULL; }

    Nox_ASTOperator op = NOX_AST_OR;

    NOX_DEBUG_LOG(NOX_DEBUG_INFO,
      "PARSER",
      "parse_logical_or / while",
      "alocando 'node'\n"
    );
    NoxObject_AST_node* node = (NoxObject_AST_node*)
      NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));
    if (node == NULL) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "PARSER",
        "parse_logical_or / while",
        "falha na alocação de 'node'\n"
      );
      NoxParser_ast_free(left);
      NoxParser_ast_free(right);
      return NULL;
    }

    node->type = NOX_AST_BINARY;
    node->data.binary.left = left;
    node->data.binary.op_token = op_token;
    node->data.binary.op = op;
    node->data.binary.right = right;

    NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
      "PARSER",
      "parse_logical_or / while",
      "'node' adicionado à 'left'\n"
    );
    left = node;
    curr = NoxParser_peek(p, 0);
  }

  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
    "PARSER",
    "parse_logical_or",
    "finalizado\n"
  );
  return left;
}



/*
- Função: NoxParser_parse_condition

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Analisar e construir nós AST para uma
condição

- Funcionamento:
1. Valida @p. Se inválido: retorna NULL.

2. Confirma que o token atual é IF; guarda-o em
   $if_token e consome 'if'.

3. Se o próximo token for '{', Nox_NEW_LINE ou EOF:
   registra erro "expected expression after 'if'"
   e retorna NULL.

4. Obtém a condição com
   NoxParser_parse_logical_or. Se NULL: retorna
   NULL.

5. Pula linhas e obtém o bloco 'then' com
   NoxParser_parse_block. Se NULL: registra erro
   e libera a condição.

6. Pula linhas; se houver ELSE, consome-o e:
   - se vier IF, chama recursivamente
     NoxParser_parse_condition ('else if') e
     coloca o nó num array;
   - senão, usa NoxParser_parse_block.

7. Aloca o nó NOX_AST_IF e preenche if_token,
   else_token, condition, then_branch e
   else_branch (que pode ser NULL).

- Consumo de tokens:
  - IF / ELSE
  - Tokens de NoxParser_parse_logical_or
  - Tokens de NoxParser_parse_block
  - Tokens de NoxParser_parse_comparison

- Retorno:
  * Ponteiro para o nó AST (NoxObject_AST_node*)
  ! NULL

- Notas:
  * Implementa associatividade à esquerda.
*/

/*
- Função: NoxParser_condition_destructor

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
    NoxParser_condition_copier.
*/
static inline void
  NoxParser_condition_destructor(void* element)
{
  if (element == NULL) return;

  NoxParser_ast_free(*(NoxObject_AST_node**)element);
}

/*
- Função: NoxParser_condition_copier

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
static inline Nox_BooleanType
  NoxParser_condition_copier(
    void* dest, const void* src
  ) {
  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
    "PARSER",
    "condition_copier",
    "dest=%p | src=%p\n",
    dest, (void*)src
  );
  if (dest == NULL || src == NULL)
    { return NOX_BOOL_FALSE; }

  NoxObject_AST_node* s = *(NoxObject_AST_node* const *)src;
  if (s == NULL) {
    *(NoxObject_AST_node**)dest = NULL;
    return NOX_BOOL_TRUE;
  }

  NoxObject_AST_node* d = (NoxObject_AST_node*)
    NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));
  if (d == NULL)
    { return NOX_BOOL_FALSE; }

  d->type = s->type;
  d->data = s->data;

  switch (s->type) {
    case NOX_AST_LITERAL: break;
    case NOX_AST_IDENTIFIER: break;

    case NOX_AST_UNARY:
      d->data.unary.operation = NULL;

      if (!NoxParser_condition_copier(
        (void*)&d->data.unary.operation,
        (void*)&s->data.unary.operation
      )) {
        d->data.unary.operation = NULL;
        NoxParser_ast_free(d);
        return NOX_BOOL_FALSE;
      }

      d->data.token =         s->data.token;
      d->data.unary.token =   s->data.unary.token;
      d->data.unary.operand = s->data.unary.operand;
      break;

    case NOX_AST_BINARY:
      d->data.binary.op =    s->data.binary.op;
      d->data.binary.left =  NULL;
      d->data.binary.right = NULL;

      if (
        !NoxParser_condition_copier(
          (void*)&d->data.binary.left,
          (void*)&s->data.binary.left
        ) ||
        !NoxParser_condition_copier(
          (void*)&d->data.binary.right,
          (void*)&s->data.binary.right
        )
      ) {
        NoxParser_ast_free(d);
        return NOX_BOOL_FALSE;
      }
      break;

    case NOX_AST_BLOCK:
      d->data.block.statements = NULL;

      if (s->data.block.statements != NULL) {
        NoxObject_dynamic_array* b = NoxDynaArr_create(
          sizeof(NoxObject_AST_node*),
          NoxParser_condition_copier,
          NoxParser_condition_destructor,
          NULL
        );
        if (b == NULL) {
          NoxParser_ast_free(d);
          return NOX_BOOL_FALSE;
        }

        for (size_t i = 0; i < s->data.block.statements->count; i++) {
          void* src_slot = (char*)s->data.block.statements->data
                            + i * s->data.block.statements->element_size;
          NoxObject_AST_node* child = *(NoxObject_AST_node**)src_slot;

          if (!NoxDynaArr_push(b, &child, sizeof(NoxObject_AST_node*))) {
            NoxDynaArr_free(b);
            NoxParser_ast_free(d);
            return NOX_BOOL_FALSE;
          }
        }

        d->data.block.statements = b;
      }
      d->data.block.brace_token = s->data.block.brace_token;
      break;


    case NOX_AST_ASSIGNMENT:
      d->data.assignment.type          = s->data.assignment.type;
      d->data.assignment.explicit_type = s->data.assignment.explicit_type;

      d->data.assignment.identifier = NULL;
      d->data.assignment.value =      NULL;

      if (
        !NoxParser_condition_copier(
          (void*)&d->data.assignment.identifier,
          (void*)&s->data.assignment.identifier
        ) ||
        !NoxParser_condition_copier(
          (void*)&d->data.assignment.value,
          (void*)&s->data.assignment.value
        )
      ) {
        NoxParser_ast_free(d);
        return NOX_BOOL_FALSE;
      }
      break;

    case NOX_AST_IF: {
      d->data.if_statement.condition = NULL;

      if (
        !NoxParser_condition_copier(
          (void*)&d->data.if_statement.condition,
          (void*)&s->data.if_statement.condition
        )
      ) {
        NoxParser_ast_free(d);
        return NOX_BOOL_FALSE;
      }

      d->data.if_statement.then_branch = NULL;
      d->data.if_statement.else_branch = NULL;

      if (s->data.if_statement.then_branch != NULL) {
        NoxObject_dynamic_array* tb = NoxDynaArr_create(
          sizeof(NoxObject_AST_node*),
          NoxParser_condition_copier,
          NoxParser_condition_destructor,
          NULL
        );
        if (tb == NULL) {
          NoxParser_ast_free(d);
          return NOX_BOOL_FALSE;
        }

        for (size_t i = 0; i < s->data.if_statement.then_branch->count; i++) {
          void* src_slot = (char*)s->data.if_statement.then_branch->data
                           + i * s->data.if_statement.then_branch->element_size;
          NoxObject_AST_node* child = *(NoxObject_AST_node**)src_slot;

          if (!NoxDynaArr_push(tb, &child, sizeof(NoxObject_AST_node*))) {
            NoxDynaArr_free(tb);
            NoxParser_ast_free(d);
            return NOX_BOOL_FALSE;
          }
        }

        d->data.if_statement.then_branch = tb;
      }

      if (s->data.if_statement.else_branch != NULL) {
        /*
         * then_branch já está em d: ast_free(d) libera.
         * eb ainda não foi atribuído a d: liberado aqui se falhar.
         */
        NoxObject_dynamic_array* eb = NoxDynaArr_create(
          sizeof(NoxObject_AST_node*),
          NoxParser_condition_copier,
          NoxParser_condition_destructor,
          NULL
        );
        if (eb == NULL) {
          NoxParser_ast_free(d);
          return NOX_BOOL_FALSE;
        }

        for (size_t i = 0; i < s->data.if_statement.else_branch->count; i++) {
          void* src_slot = (char*)s->data.if_statement.else_branch->data
                           + i * s->data.if_statement.else_branch->element_size;
          NoxObject_AST_node* child = *(NoxObject_AST_node**)src_slot;

          if (!NoxDynaArr_push(eb, &child, sizeof(NoxObject_AST_node*))) {
            NoxDynaArr_free(eb);
            NoxParser_ast_free(d);
            return NOX_BOOL_FALSE;
          }
        }

        d->data.if_statement.else_branch = eb;
      }
      break;
    }

    case NOX_AST_WHILE: {
      d->data.while_statement.condition = NULL;
      d->data.while_statement.body =      NULL;

      if (
        !NoxParser_condition_copier(
          (void*)&d->data.while_statement.condition,
          (void*)&s->data.while_statement.condition
        )
      ) {
        NoxParser_ast_free(d);
        return NOX_BOOL_FALSE;
      }

      NoxObject_dynamic_array* body = NoxDynaArr_create(
          sizeof(NoxObject_AST_node*),
          NoxParser_condition_copier,
          NoxParser_condition_destructor,
          NULL
        );
        if (body == NULL) {
          NoxParser_ast_free(d);
          return NOX_BOOL_FALSE;
        }

        size_t body_count = (s->data.while_statement.body != NULL)
          ? s->data.while_statement.body->count : 0;

        for (size_t i = 0; i < body_count; i++) {
          void* src_slot = (char*)s->data.while_statement.body->data
                           + i * s->data.while_statement.body->element_size;
          NoxObject_AST_node* child = *(NoxObject_AST_node**)src_slot;

          if (!NoxDynaArr_push(body, &child, sizeof(NoxObject_AST_node*))) {
            NoxDynaArr_free(body);
            NoxParser_ast_free(d);
            return NOX_BOOL_FALSE;
          }
        }

        d->data.while_statement.body = body;
    } break;

    default:
      break;
  }

  *(NoxObject_AST_node**)dest = d;
  return NOX_BOOL_TRUE;
}


/*
- Função: NoxParser_parse_jump

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Converter 'break' ou 'continue' em um nó AST e
rejeitar o uso fora de um loop.

- Funcionamento:
1. Valida @p. Se inválido: retorna NULL.

2. Guarda o token atual em $t e consome-o.

3. Se @p->loop_depth == 0: registra erro de
   sintaxe ("'<palavra>' outside loop") e retorna
   NULL.

4. Aloca o nó e define @n->type como NOX_AST_BREAK
   quando o token é BREAK, senão NOX_AST_CONTINUE.

5. Guarda $t em @n->data.token e retorna o nó.

- Consumo de tokens:
  - BREAK
  - CONTINUE

- Retorno:
  * Ponteiro para o nó AST (NoxObject_AST_node*)
  ! NULL

- Notas:
  * loop_depth é incrementado/decrementado em
    NoxParser_parse_while ao entrar/sair do
    corpo do loop.
*/
static inline NoxObject_AST_node*
  NoxParser_parse_jump
    (NoxObject_parser_info* p)
{
  if (!NoxParser_is_info_valid(p))
    { return NULL;}

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_jump",
    "iniciado\n"
  );

  NoxObject_token* t =
    NoxParser_peek(p, 0);

  // consome 'break' / 'continue'
  NoxParser_advance(p, 1); 

  if (p->loop_depth == 0) {
    NoxError_free(
      NoxParser_create_error(
        p, NULL,
        NOX_ERROR,
        NOX_ERROR_SYNTAX,
        t->line,
        t->column,
        t->column + t->length,
        "\"%s\" outside loop",
        t->type == NOX_BREAK ? "break" : "continue"
      )
    );
    return NULL;
  }

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_jump",
    "criando nó\n"
  );
  NoxObject_AST_node* node = (NoxObject_AST_node*)
    NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));
  if (node == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_jump",
      "não foi possível criar nó\n"
    );
    return NULL;
  }

  node->type = (t->type == NOX_BREAK) 
    ? NOX_AST_BREAK 
    : NOX_AST_CONTINUE;

  node->data.token = t;
  return node;
}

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
static inline NoxObject_AST_node*
  NoxParser_parse_condition(
    NoxObject_parser_info* p
  );

static inline NoxObject_AST_node*
  NoxParser_parse_block_node(
    NoxObject_parser_info* p
  );

static inline NoxObject_AST_node*
  NoxParser_parse_incdec
  (NoxObject_parser_info* p);

static inline NoxObject_dynamic_array*
  NoxParser_parse_block
  (NoxObject_parser_info* p) {
  if (!NoxParser_is_info_valid(p))
    { return NULL; }

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_block",
    "iniciado\n"
  );

  // Blocos são iniciados por '{'
  if (!NoxParser_expect(p, NOX_LBRACE, "expected \"{\""))
  { return NULL; }

  const NoxObject_token* opened_brace =
    NoxParser_peek(p, 0);
  NoxParser_advance(p, 1); // Consome '{'

  // unnecessary use of semicolon
  if (NoxParser_match(p, NOX_SEMICOLON, 0)) {
    const NoxObject_token* t =
      NoxParser_peek(p, 0); // ';'

    NoxError_free(
      NoxParser_create_error(
        p, NULL,
        NOX_WARNING,
        NOX_ERROR_WARNING,
        t->line, t->column,
        t->column + t->length,
        "unnecessary semicolon after block opening; use newline instead"
      )
    );
  }

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_block",
    "criando nota 'opened here' para erros\n"
  );
  
  NoxObject_error_note* note = 
    NoxError_create_note(
      "opened here:",
      opened_brace->line,
      opened_brace->column,
      opened_brace->column +
        opened_brace->length
    );

  if (note == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_block",
      "erro ao criar nota\n"
    );
    // A nota vazia não impede a criação do erro,
    // por isso não tem return nesse escopo.
  }

  /*
   * A posse da nota passa para create_error quando ela é repassada
   * (erros de bloco não fechado). Nos outros returns, quem libera é
   * este parse_block, via destructor(&note).
   */

  // Criação do array de nodes para o bloco
  NoxObject_dynamic_array* arr =
    NoxDynaArr_create(
      sizeof(NoxObject_AST_node*),
      NoxParser_condition_copier,
      NoxParser_condition_destructor,
      NULL
    );

  if (arr == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_block",
      "falha ao criar array de nodes\n"
    );

    NoxError_note_destructor(&note);
    return NULL;
  }

  while (!NoxParser_match(p, NOX_RBRACE, 0)) {
    NoxObject_AST_node* stmt = NULL;
    if (NoxParser_match(p, NOX_EOF_TOKEN, 0)) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "PARSER",
        "parse_block",
        "bloco não fechado | pos=%zu\n",
        p->pos
      );

      const NoxObject_token* t =
        NoxParser_peek(p, 0);
      
      NoxError_free(
      NoxParser_create_error(
          p, note,
          NOX_ERROR,
          NOX_ERROR_SYNTAX,
          t->line,
          t->column,
          t->column + t->length,
          "expected \"}\""
        )
      );

      // Libera array
      NoxDynaArr_free(arr);
      return NULL;
    }

    while (
      NoxParser_match(p, NOX_NEW_LINE, 0) ||
      NoxParser_match(p, NOX_SEMICOLON, 0)
    ) { NoxParser_advance(p, 1); }

    // '}' fechando bloco -> para loop
    if (NoxParser_match(p, NOX_RBRACE, 0)) { 
        if (NoxParser_match(p, NOX_SEMICOLON, 1)) {
          const NoxObject_token* t =
            NoxParser_peek(p,1);

          NoxError_free(
            NoxParser_create_error(
              p, NULL,
              NOX_WARNING,
              NOX_ERROR_WARNING,
              t->line,
              t->column,
              t->column + t->length,
              "unnecessary semicolon after block closure; use newline instead"
            )
          );
        }

        break; 
      }

    if (
      NoxParser_match(p, NOX_CONTINUE, 0) ||
      NoxParser_match(p, NOX_BREAK, 0)
    ) { stmt = NoxParser_parse_jump(p); }

    else if (NoxParser_match(p, NOX_LBRACE, 0))
      { stmt = NoxParser_parse_block_node(p); }

    else if (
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
    ) { stmt = NoxParser_parse_incdec(p); }

    // token 'else' -> fecha bloco à força e dá erro
    else if (NoxParser_match(p, NOX_ELSE, 0)) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "PARSER",
        "parse_block",
        "bloco não fechado | pos=%zu\n",
        p->pos
      );

      const NoxObject_token* t =
        NoxParser_peek(p, 0);
      
      NoxError_free(
      NoxParser_create_error(
          p, note,
          NOX_ERROR,
          NOX_ERROR_SYNTAX,
          t->line,
          t->column,
          t->column + t->length,
          "expected \"}\""
        )
      );
      NoxDynaArr_free(arr);
      NoxParser_skip_unclosed_block(p);
      return NULL;
    }



    else if (
      NoxParser_match(p, NOX_IDENTIFIER, 0) &&
      (
        NoxParser_match(p, NOX_ASSIGN, 1) ||
        NoxParser_is_assign_operator(
          NoxParser_peek(p, 1),
          0, 1, 1, 1, 1, 1
        ) ||
        NoxParser_match(p, NOX_PIPE, 1)
      )
    ) {
      stmt = NoxParser_parse_assignment(p);
    }

    else if (NoxParser_match(p, NOX_LITERAL, 0))
    { 
      if (
          NoxParser_peek(p, 0)->literal_type == 
            NOX_VALUE_INT_LITERAL 
        ||
          NoxParser_peek(p, 0)->literal_type ==
            NOX_VALUE_FLOAT_LITERAL
        ) {
        NOX_DEBUG_LOG(NOX_DEBUG_INFO,
          "PARSER",
          "parse_block",
          "iniciando 'parse_expression'\n"
        );
        stmt = NoxParser_parse_expression(p);
      }

      // Null is handled as a plain literal, like strings and booleans.
      else if (
        NoxParser_peek(p, 0)->literal_type ==
          NOX_VALUE_STRING_LITERAL
        ||
        NoxParser_peek(p, 0)->literal_type ==
          NOX_VALUE_TRUE
        ||
        NoxParser_peek(p, 0)->literal_type ==
          NOX_VALUE_FALSE
        ||
        NoxParser_peek(p, 0)->literal_type ==
          NOX_VALUE_NULL_LITERAL
      ) {
        NOX_DEBUG_LOG(NOX_DEBUG_INFO,
          "PARSER",
          "parse_block",
          "criando node literal\n"
        );

        stmt = (NoxObject_AST_node*)
          NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));

        if (stmt == NULL) {
          NOX_DEBUG_LOG(
            NOX_DEBUG_ERROR,
            "PARSER",
            "parse_block",
            "falha ao alocar node\n"
          );

          NoxError_note_destructor(&note);
          NoxDynaArr_free(arr);
          return NULL;
        }

        stmt->type = NOX_AST_LITERAL;
        stmt->data.token = NoxParser_peek(p, 0);
        NoxParser_advance(p, 1);
      }
    }

    else if (NoxParser_match(p, NOX_IF, 0)) {
      NOX_DEBUG_LOG(NOX_DEBUG_INFO,
        "PARSER",
        "parse_block",
        "iniciando 'parse_condition'\n"
      );

      stmt = NoxParser_parse_condition(p); 
    }

    else {
      NOX_DEBUG_LOG(NOX_DEBUG_INFO,
        "PARSER",
        "parse_block",
        "iniciando 'parse_logical_or'\n"
      );
      stmt = NoxParser_parse_logical_or(p); 
    }

    if (stmt == NULL) {
      NoxError_note_destructor(&note);
      NoxDynaArr_free(arr);
      return NULL;
    }

    if (!NoxDynaArr_push(arr, &stmt, sizeof(NoxObject_AST_node*))) {
      NoxParser_ast_free(stmt);
      NoxError_note_destructor(&note);
      NoxDynaArr_free(arr);
      return NULL;
    }

    /* array copiou; libera o original */
    NoxParser_ast_free(stmt);
  }

  NoxParser_advance(p, 1); // consome '}'
  NoxError_note_destructor(&note);
  return arr;
}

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
static inline NoxObject_AST_node*
  NoxParser_parse_block_node(
    NoxObject_parser_info* p
  ) {
  if (!NoxParser_is_info_valid(p))
    { return NULL; }

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_block_node",
    "iniciado\n"
  );

  if (!NoxParser_match(p, NOX_LBRACE, 0)) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_block_node",
      "token atual não é '{'\n"
    );
    return NULL;
  }

  NoxObject_token* token =
    NoxParser_peek(p, 0);

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_block_node",
    "processando statements\n"
  );
  NoxObject_dynamic_array* stmts =
    NoxParser_parse_block(p);

  if (stmts == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_block_node",
      "erro enquanto processava statements\n"
    );

    return NULL;
  }

  NoxObject_AST_node* node = (NoxObject_AST_node*)
    NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));

  if (node == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_block_node",
      "falha ao alocar node\n"
    );

    NoxDynaArr_free(stmts);
    return NULL;
  }

  node->type = NOX_AST_BLOCK;
  node->data.block.brace_token = token;
  node->data.block.statements = stmts;
  return node;
}

// PARSE CONDITION
static inline NoxObject_AST_node*
  NoxParser_parse_condition(
    NoxObject_parser_info* p
  ) {
  if (!NoxParser_is_info_valid(p))
    { return NULL; }

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_condition",
    "iniciado\n"
  );

  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
    "PARSER",
    "parse_condition",
    "token atual: %s\n",
    NoxDebug_show_token(NoxParser_peek(p, 0))
  );
  if (!NoxParser_match(p, NOX_IF, 0)) 
    { return NULL; }

  NoxObject_token* if_token =
    NoxParser_peek(p, 0);

  NoxParser_advance(p, 0); // consome 'if'

  // Verifica se a condição está ausente
  const NoxObject_token* start =
    NoxParser_peek(p, 0);

  if (
    start != NULL &&
    (
      start->type == NOX_LBRACE ||
      start->type == NOX_EOF_TOKEN ||
      start->type == NOX_NEW_LINE
    )
  ) {
    NoxError_free(
    NoxParser_create_error(
        p, NULL,
        NOX_ERROR,
        NOX_ERROR_SYNTAX,
        start->line,
        start->column,
        start->column + start->length,
        "expected expression after \"if\""
      )
    );

    return NULL;
  }

  // ---- CONDITION ----
  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_condition",
    "obtendo condição\n"
  );
  NoxObject_AST_node* condition =
    NoxParser_parse_logical_or(p);
  if (condition == NULL) {
    NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
      "PARSER",
      "parse_condition",
      "não foi possível obter condição\n"
    );

    return NULL;
  }
  else {
    NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
      "PARSER",
      "parse_condition",
      "condição obtida: %s | token=%s | if_token=%s\n",
      NoxDebug_show_ast_type(condition),
      NoxDebug_show_token(NoxAST_get_first_token(condition)),
      NoxDebug_show_token(if_token)
    );
  }

  // ---- ---- (condition)
  // Skip every consecutive newline before the 'then' block.
  while (NoxParser_match(p, NOX_NEW_LINE, 0))
    { NoxParser_advance(p, 0); }
  // ---


  // ---- THEN ----
  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_condition",
    "criando bloco 'then'\n"
  );
  NoxObject_dynamic_array* then_block = 
    NoxParser_parse_block(p);

  if (then_block == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_condition",
      "bloco 'then' = NULL\n"
    );

    // 'parse_block' already created a error 'expected {'
    NoxParser_ast_free(condition);
    return NULL;
  }

  // ---- ---- (then)

  // Pula linhas
  while (NoxParser_match(p, NOX_NEW_LINE, 0))
    { NoxParser_advance(p, 0); }
  // ---

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_condition",
    "existe bloco 'else': %s\n",
    NoxParser_match(p, NOX_ELSE, 0) ? "true" : "false"
  );

  // ---- ELSE ----
  NoxObject_token* else_token = NULL;

  NoxObject_dynamic_array* else_block = NULL;
  if (NoxParser_match(p, NOX_ELSE, 0)) {
    else_token = NoxParser_peek(p, 0);
    NoxParser_advance(p, 0); // Consome 'else'
    NOX_DEBUG_LOG(NOX_DEBUG_INFO,
      "PARSER",
      "parse_condition",
      "coletando bloco 'else'\n"
    );

    if (NoxParser_match(p, NOX_IF, 0)) {
      // 'else if [...] {...}'
      NoxObject_AST_node* nested =
        NoxParser_parse_condition(p);
      if (nested == NULL) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "PARSER",
          "parse_condition",
          "nested = NULL\n"
        );

        NoxParser_ast_free(condition);
        NoxDynaArr_free(else_block);
        NoxDynaArr_free(then_block);
        return NULL;
      }

      else_block = NoxDynaArr_create(
        sizeof(NoxObject_AST_node*),
        NoxParser_condition_copier,
        NoxParser_condition_destructor,
        NULL
      );

      if (
        else_block == NULL ||
        !NoxDynaArr_push(else_block, &nested, sizeof(NoxObject_AST_node*))
      ) {
        // Internal failure: no user-facing syntax error here.
        NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "PARSER",
          "parse_condition",
          "falha interna ao montar bloco 'else if'\n"
        );
        NoxDynaArr_free(else_block);
        NoxParser_ast_free(nested);
        NoxParser_ast_free(condition);
        NoxDynaArr_free(then_block);
        return NULL;
      }
      NoxParser_ast_free(nested); // array já fez deep-copy
    }

    else {
      else_block = NoxParser_parse_block(p);
    }

    if (else_block == NULL) {
      NOX_DEBUG_LOG(NOX_DEBUG_INFO,
        "PARSER",
        "parse_condition",
        "bloco 'else' vazio\n"
      );
    }
  }

  // ---- ---- (else)

  // Monta nó NOX_AST_IF
  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_condition",
    "criando nó NOX_AST_IF\n"
  );
  NoxObject_AST_node* node = (NoxObject_AST_node*)
    NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));
  if (node == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_condition",
      "não foi possível criar nó\n"
    );
    NoxParser_ast_free(condition);
    NoxDynaArr_free(then_block);
    if (else_block) NoxDynaArr_free(else_block);
    return NULL;
  }

  node->type = NOX_AST_IF;

  // tokens
  node->data.if_statement.if_token = if_token;
  node->data.if_statement.else_token = else_token;

  // condition
  node->data.if_statement.condition   = condition;

  // branchs
  node->data.if_statement.then_branch = then_block;
  node->data.if_statement.else_branch = else_block; // pode ser NULL

  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
    "PARSER",
    "parse_condition",
    "no=%s | cond=%s | then=%zu stmt(s) | else=%s (%zu stmt(s)) | if=%s | else_token=%s\n",
    NoxDebug_show_ast_type(node),
    NoxDebug_show_ast_type(condition),
    then_block->count,
    (else_block != NULL) ? "presente" : "ausente",
    (else_block != NULL) ? else_block->count : 0,
    NoxDebug_show_token(if_token),
    NoxDebug_show_token(else_token)
  );

  return node;
}


/*
- Função: NoxParser_parse_while

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Analisar um laço 'while', gerando o nó NOX_AST_WHILE
com condição e corpo.

- Funcionamento:
1. Valida @p. Se inválido: retorna NULL.

2. Confirma que o token atual é WHILE, guarda-o em
   $while_token e consome 'while'.

3. Pula NEW_LINEs. Se o próximo for '{', EOF ou
   Nox_NEW_LINE: registra erro
   "expected expression after 'while'" e retorna
   NULL.

4. Obtém a condição com
   NoxParser_parse_logical_or. Se NULL: retorna
   NULL.

5. Pula NEW_LINEs, incrementa @p->loop_depth,
   obtém o corpo com NoxParser_parse_block e
   decrementa @p->loop_depth.

6. Se o corpo falhar: libera a condição e retorna
   NULL.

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
  * loop_depth é o que permite a NoxParser_parse_jump
    aceitar 'break'/'continue' dentro do corpo.
  * Em falha de alocação, libera condição e corpo.
*/
static inline NoxObject_AST_node*
  NoxParser_parse_while
    (NoxObject_parser_info* p)
{
  if (!NoxParser_is_info_valid(p))
    { return NULL;}

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_while",
    "iniciado\n"
  );

  if (!NoxParser_match(p, NOX_WHILE, 0)) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_while",
      "token atual não é 'while'\n"
    );

    return NULL;
  }

  NoxObject_token* while_token =
    NoxParser_peek(p, 0);
  NoxParser_advance(p, 1); // Consome 'while'

  // Pula linha
  while (NoxParser_match(p, NOX_NEW_LINE, 0))
    { NoxParser_advance(p, 1); }
  // ----

  if (
      NoxParser_match(p, NOX_LBRACE, 0) ||
      NoxParser_match(p, NOX_EOF_TOKEN, 0) ||
      NoxParser_match(p, NOX_NEW_LINE, 0)
    ) {
    NoxError_free(
    NoxParser_create_error(
        p, NULL,
        NOX_ERROR,
        NOX_ERROR_SYNTAX,
        while_token->line,
        while_token->column,
        while_token->column + while_token->length,
        "expected expression after \"while\""
      )
    );
    return NULL;
  }

  NoxObject_AST_node* condition =
    NoxParser_parse_logical_or(p);
  if (condition == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_while",
      "condition = NULL\n"
    );
    return NULL;
  }

  // Pula linha
  while (NoxParser_match(p, NOX_NEW_LINE, 0))
    { NoxParser_advance(p, 1); }
  // ----

  p->loop_depth++;
  NoxObject_dynamic_array* body =
    NoxParser_parse_block(p);
  p->loop_depth--;

  if (body == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_while",
      "body = NULL\n"
    );
    NoxParser_ast_free(condition);
    return NULL;
  }

  NoxObject_AST_node* node = (NoxObject_AST_node*)
    NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));
  if (node == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "PARSER",
      "parse_while",
      "failed to allocate main node\n"
    );

    NoxParser_ast_free(condition);
    NoxDynaArr_free(body);
    return NULL;
  }

  node->type = NOX_AST_WHILE;

  node->data.while_statement.while_token = while_token;
  node->data.while_statement.body = body;
  node->data.while_statement.condition = condition;

  return node;
}

// =========================