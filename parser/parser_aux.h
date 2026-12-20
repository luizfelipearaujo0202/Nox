#pragma once

#include "../structures/structures.h"
#include "../structures/ast_structures.h"
#include "../error/error_registry.h"
#include "../error.h"

#include "../aux_files/debug.h"

#include <stdarg.h>

/*
Auxiliar functions
*/

/*
- Função: NoxParser_create_error

- Parâmetros:
  @p        - Informações do parser (precisa ter
              p->errors->registry válido)
  @note     - Nota opcional ("opened here") ou NULL
  @severity - Severidade (ERROR, WARNING, ...)
  @type     - Tipo do erro (Nox_ERROR_SYNTAX, ...)
  @line     - Linha do fonte
  @c_start  - Coluna inicial
  @c_end    - Coluna final
  @format   - Format string da mensagem
  @...      - Argumentos variádicos

- Objetivo:
Formatar, criar e registrar um erro de uma só vez,
centralizando o caminho usado por todas as funções
do parser.

- Funcionamento:
1. Valida @p, o registry e @format.
   Se algum faltar: retorna NULL.

2. Formata a mensagem em $msg com vsnprintf
   (limite de 512 bytes).

3. Cria o erro com NoxError_create e registra
   no registry com NoxError_register.

4. Se o registro falhar: libera o erro e retorna
   NULL. Caso contrário devolve o ponteiro.

- Retorno:
  * Ponteiro para o erro criado/registrado
  ! NULL

- Notas:
  * Muitos chamadores liberam o retorno na hora:
    o erro vive no registry, não nesse ponteiro.
*/
static inline NoxObject_error*
NoxParser_create_error(
    NoxObject_parser_info* p,
    NoxObject_error_note* note,
    Nox_ErrorSeverity severity,
    Nox_ErrorType type,
    int line,
    int c_start,
    int c_end,
    const char* format,
    ...
) {
  if (
    p == NULL ||
    p->errors == NULL ||
    p->errors->registry == NULL ||
    format == NULL
  )
    { return NULL; }

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "create_error",
    "line=%d | col=%d-%d | type=%d | fmt='%s'\n",
    line, c_start, c_end, (int)type, format
  );

  char msg[512];
  va_list args;
  va_start(args, format);
  vsnprintf(msg, sizeof(msg), format, args);
  va_end(args);

  NoxObject_error* e = NoxError_create(
    p->errors->filename,
    type,
    severity,
    msg,
    line,
    c_start,
    c_end,
    note
  );
  if (e == NULL)
    { return NULL; }

  if (!NoxError_register(
    p->errors->registry,
    e
  )) {
    NoxError_free(e);
    return NULL;
  }
  return e;
}

/*
- Função: NoxParser_is_info_valid

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Verificar se o parser tem tokens disponíveis para
continuar a leitura.

- Funcionamento:
1. Verifica @p, @p->tokens, @p->count e se
   @p->pos ainda está dentro do array.

2. Retorna NOX_BOOL_TRUE somente quando
   todos os checks passam.

- Retorno:
  Booleano (Nox_BooleanType)
  * NOX_BOOL_TRUE
  ! NOX_BOOL_FALSE

- Notas:
  * É o guarda usado no início de quase todas as
    funções de parsing.
*/
static inline Nox_BooleanType
  NoxParser_is_info_valid(NoxObject_parser_info* p) {
    if (p != NULL) {
      NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
        "PARSER",
        "is_info_valid",
        "p=%p | tokens=%p | pos=%zu | count%zu\n",
        (void*)p, (void*)p->tokens, p->pos, p->count
      );
    }
    return (
      p == NULL ||
      p->tokens == NULL ||
      p->pos >= p->count ||
      p->count == 0
    )
    ? NOX_BOOL_FALSE
    : NOX_BOOL_TRUE;
  }

/*
- Função: NoxParser_is_token_null

- Parâmetros:
  @t        - Token a ser verificado

- Objetivo:
Verificar se um token é ausente ou inválido para
leitura (ponteiro nulo ou sem lexema).

- Funcionamento:
1. Retorna verdadeiro se @t == NULL ou se
   @t->start == NULL.

- Retorno:
  Booleano (Nox_BooleanType)
  * NOX_BOOL_TRUE
  ! NOX_BOOL_FALSE

- Notas:
  * Usada por NoxParser_is_operator antes de
    acessar @t->type.
*/
static inline Nox_BooleanType
  NoxParser_is_token_null(const NoxObject_token* t) {
    return (t == NULL || t->start == NULL)
    ? NOX_BOOL_TRUE
    : NOX_BOOL_FALSE;
  }

/*
- Função: NoxParser_is_operator

- Parâmetros:
  @t          - Token a ser testado
  @is_plus   - 1 para aceitar PLUS
  @is_minus  - 1 para aceitar MINUS
  @is_star   - 1 para aceitar STAR
  @is_slash  - 1 para aceitar SLASH
  @is_percent - 1 para aceitar PERCENT

- Objetivo:
Dizer se @t é um operador aritmético dentre os
habilitado pelas flags, sem consumir tokens.

- Funcionamento:
1. Se @t for nulo/inválido: retorna falso.

2. Compara @t->type com cada tipo cuja flag
   esteja ligada.

3. Retorna verdadeiro no primeiro match; senão
   falso.

- Retorno:
  Booleano (Nox_BooleanType)
  * NOX_BOOL_TRUE
  ! NOX_BOOL_FALSE

- Notas:
  * As flags permitem ao chamador restringir a
    precedência (ex.: fatores só aceitam
    star/slash/percent).
*/
static inline  Nox_BooleanType
  NoxParser_is_operator(
    const NoxObject_token* t,
    int is_plus,
    int is_minus,
    int is_star,
    int is_slash,
    int is_percent
  )
  {
    NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
      "PARSER",
      "is_operator",
      "token=%s | tipo=%s | flags=%d%d%d%d%d\n",
      NoxDebug_show_token(t),
      NoxDebug_token_type_name(
        (t != NULL) ? t->type : NOX_EOF_TOKEN
      ),
      is_plus, is_minus, is_star, is_slash, is_percent
    );
    if (NoxParser_is_token_null(t)) 
      { return NOX_BOOL_FALSE; }
    return 
      ( (is_plus == 1 && t->type == NOX_PLUS) ||
        (is_minus == 1 && t->type == NOX_MINUS) ||
        (is_star == 1 && t->type == NOX_STAR) ||
        (is_slash == 1 && t->type == NOX_SLASH) ||
        (is_percent == 1 && t->type == NOX_PERCENT)
      ) 
      ? NOX_BOOL_TRUE 
      : NOX_BOOL_FALSE ; }

static inline Nox_BooleanType
  NoxParser_is_assign_operator(
    const NoxObject_token* t,
    int simple,
    int plus,
    int minus,
    int star,
    int slash,
    int module
  ) {
  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
    "PARSER",
    "is_assign_operator",
    "token=%s | tipo=%s | flags=%d%d%d%d%d%d\n",
    NoxDebug_show_token(t),
    NoxDebug_token_type_name(
      (t != NULL) ? t->type : NOX_EOF_TOKEN
    ),
    simple, plus, minus, star, slash, module
  );

  if (NoxParser_is_token_null(t)) 
      { return NOX_BOOL_FALSE; }
    return 
      ( 
        (simple && t->type == NOX_ASSIGN) ||
        (plus   && t->type == NOX_PLUS_ASSIGN) ||
        (minus  && t->type == NOX_MINUS_ASSIGN) ||
        (star   && t->type == NOX_STAR_ASSIGN) ||
        (slash  && t->type == NOX_SLASH_ASSIGN) ||
        (module && t->type == NOX_PERCENT_ASSIGN)
      ) 
      ? NOX_BOOL_TRUE 
      : NOX_BOOL_FALSE;
}

/*
- Função: NoxParser_ast_free

- Parâmetros:
  @n        - Raiz da subárvore a ser liberada

- Objetivo:
Liberar recursivamente uma árvore AST e todos os
arrays de statements que ela possui.

- Funcionamento:
1. Se @n for NULL: não faz nada.

2. Desce conforme @n->type:
   - NOX_AST_BINARY: libera left e right;
   - NOX_AST_BLOCK: libera data.block.statements;
   - NOX_AST_ASSIGNMENT: libera identifier e value;
   - NOX_AST_IF: libera condition, then_branch e
     else_branch;
   - NOX_AST_WHILE: libera condition e body;
   - NOX_AST_UNARY: libera data.unary.operation;
   - Literal/Identifier e demais: sem filhos.

3. Libera o próprio @n no final.

- Retorno:
  void

- Notas:
  * @n é o ponteiro original; não é usado depois.
  * Não confundir com NoxParser_program_free,
    que libera o contêiner NoxObject_AST_program.
*/
static inline void
  NoxParser_ast_free(NoxObject_AST_node* n)
{
  if (n == NULL) return;

  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
    "PARSER",
    "ast_free",
    "node=%p | type=%s\n",
    (void*)n, NoxDebug_show_ast_type(n)
  );

  switch (n->type) {
    case NOX_AST_BINARY:
      NoxParser_ast_free(n->data.binary.left);
      NoxParser_ast_free(n->data.binary.right);
      break;

    case NOX_AST_BLOCK:
      if (n->data.block.statements != NULL) {
        NoxDynaArr_free(n->data.block.statements);
      }
      break;

    case NOX_AST_ASSIGNMENT:
      NoxParser_ast_free(n->data.assignment.identifier);
      NoxParser_ast_free(n->data.assignment.value);
      break;

    case NOX_AST_IF:
      NoxParser_ast_free(n->data.if_statement.condition);
      if (n->data.if_statement.then_branch)
        NoxDynaArr_free(n->data.if_statement.then_branch);
      if (n->data.if_statement.else_branch)
        NoxDynaArr_free(n->data.if_statement.else_branch);
      break;

    case NOX_AST_WHILE:
      NoxParser_ast_free(n->data.while_statement.condition);
      if (n->data.while_statement.body)
        NoxDynaArr_free(n->data.while_statement.body);
      break;

    case NOX_AST_LITERAL: {
      if (
        n->data.token->literal_type == NOX_VALUE_NONE &&
        n->data.token->start == NULL &&
        n->data.token->column == 0 &&
        n->data.token->length == 0 &&
        n->data.token->line == 0
      ) { NOX_MEM_FREE(n->data.token); }
    } break;

    case NOX_AST_IDENTIFIER: {
      if (
        n->data.token->start == NULL &&
        n->data.token->column == 0 &&
        n->data.token->length == 0 &&
        n->data.token->line == 0
      ) { NOX_MEM_FREE(n->data.token); }
    } break;

    case NOX_AST_UNARY:
      NoxParser_ast_free(n->data.unary.operation);
      break;

    default:
      break;
  }

  NOX_MEM_FREE(n);
}


/*
- Função: NoxParser_program_free

- Parâmetros:
  @p        - Programa AST (NoxObject_AST_program*)

- Objetivo:
Liberar o programa inteiro: o array de statements
(que por sua vez libera cada nó) e o contêiner.

- Funcionamento:
1. Se @p for NULL: não faz nada.

2. Chama NoxDynaArr_free em @p->statements.

3. Libera @p.

- Retorno:
  void

- Notas:
  * O destrutor do array já cuida dos nós, então
    não é preciso chamar NoxParser_ast_free
    individualmente.
*/
static inline void
  NoxParser_program_free(NoxObject_AST_program* p)
{
  if (p == NULL) return;
  NoxDynaArr_free(p->statements);
  NOX_MEM_FREE(p);
}

// -----

/*
=======================
====     UTILS     ====
=======================
*/

/*
- Função: NoxParser_jump_newlines

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Pular linhas vazias

- Funcionamento
1. Verifica se @p é válido
  Se não: retorna

2. Inicia loop principal
  Se token atual for Nox_NEW_LINE:
    avança posição
  Se não:
    para e retorna
*/

static inline void
  NoxParser_jump_newlines
  (NoxObject_parser_info* p)
{
  if (!NoxParser_is_info_valid(p))
    { return; }

  while (p->tokens[p->pos].type == NOX_NEW_LINE)
    { p->pos++; }
}

/*
- Função: NoxParser_peek

- Parâmetros:
  @p        - Informações do parser
  @n        - Deslocamento

- Objetivo:
Retornar um ponteiro para o token 
correspondente à posição definida 
por @n

- Funcionamento:
1. Verifica se @p é válido
  Se não: retorna NULL

2. Verifica se o deslocamento é
válido
  Se não: retorna NULL

3. Retorna o token definido por @n

- Retorno: 
  * Ponteiro para token (NoxObject_token*);
  ! NULL

- Notas:
  * @n pode ser negativo, representando
    posições antes da atual
*/
static inline NoxObject_token* 
  NoxParser_peek
    (NoxObject_parser_info* p, ptrdiff_t n) {
  if (!NoxParser_is_info_valid(p)) 
    { return NULL; }

  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
    "PARSER",
    "peek",
    "pos=%zu | n=%td\n",
    p->pos, n
  );

  ptrdiff_t i = (ptrdiff_t)p->pos + n;
  if (i < 0 || i >= (ptrdiff_t)p->count)
    { return NULL; }

  return &p->tokens[i];
}

/*
- Função: NoxParser_advance

- Parâmetros:
  @p        - Informações do parser
  @n        - Quantidade de avanço

- Objetivo:
Avançar a posição do parser em uma 
quantidade definida por @n e retornar
um ponteiro para o token correspondente.

- Funcionamento:
1. Verifica se @p é válido
  Se não: retorna NULL

2. Verifica se @n está dentro do limite
do array de tokens
  Se não: retorna NULL

3. Retorna o token correspondente ao offset
(@n)
  Se @n <= 1: retorna o próximo token
  Se não: soma @n á @p->pos e retorna o
    novo token atual

- Retorno: 
  * Ponteiro para token (NoxObject_token*);
  ! NULL

- Notas:
  * @n usa o tipo size_t (unsigned),
    portanto não representa valores negativos

  * @n == 0 e @n == 1 avançam apenas uma posição
*/
static inline NoxObject_token* 
  NoxParser_advance
    (NoxObject_parser_info* p, size_t n) {
  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
    "PARSER",
    "advance",
    "pos=%zu | n=%zu\n",
    (p != NULL) ? p->pos : 0,
    n
  );
  if (!NoxParser_is_info_valid(p))
    { return NULL; }

  // n == 0 also advances one token: guard with the effective step.
  size_t step = (n <= 1) ? 1 : n;

  if (step > p->count)
    { return NULL; }

  else if (p->pos + step >= p->count) 
    { return NULL; }

  else { 
    if (n <= 1)
      {return &p->tokens[++p->pos];}
    else 
      { p->pos += n;
        return &p->tokens[p->pos];}
  }
}

/*
- Função: NoxParser_match

- Parâmetros:
  @p        - Informações do parser
  @t        - Tipo do token esperado
  @offset   - Deslocamento baseado na posição 
              atual

- Objetivo:
Verificar se o tipo do token deslocado
(p->pos + @offset) corresponde ao tipo 
de @t

- Funcionamento:
1. Verifica se @p e @p->tokens existe
  Se não: retorna NOX_BOOL_FALSE

2. Verifica se a posição resultante de
@p->pos + @offset está dentro do limite do
array de tokens
(< 0 ou >= @p->count)
  Se não: retorna NOX_BOOL_FALSE

3. Captura o token localizado no deslocamento
@offset com NoxParser_peek e guarda em 
$current
  Se o token for NULL: retorna
    NOX_BOOL_FALSE

4. Compara o tipo de $current (*.type) com @t
  Se for igual: retorna NOX_BOOL_TRUE
  Se não: retorna NOX_BOOL_FALSE

- Retorno:
  Booleano (Nox_BooleanType)
  * NOX_BOOL_TRUE
  ! NOX_BOOL_FALSE

- Notas:
  * Não avança posição do parser
*/
static inline Nox_BooleanType
  NoxParser_match(
    NoxObject_parser_info* p,
    Nox_TokenType t,
    ptrdiff_t offset
) {
    NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
      "PARSER",
      "match",
      "expected=%s | offset=%td | pos=%zu\n",
      NoxDebug_token_type_name(t),
      offset, (p != NULL) ? p->pos : 0
    );
    if (p == NULL || p->tokens == NULL)
      { return NOX_BOOL_FALSE; }

    if ((ptrdiff_t)p->pos + offset < 0 || 
        (ptrdiff_t)p->pos + offset >= 
          (ptrdiff_t)p->count)
      { return NOX_BOOL_FALSE; }

    NoxObject_token* current = NoxParser_peek(p, offset);
    if (current == NULL) 
      { return NOX_BOOL_FALSE; }

    if (current->type == t) 
      { return NOX_BOOL_TRUE; } 

    return NOX_BOOL_FALSE;
}


/*
- Função: NoxParser_expect

- Parâmetros:
  @p        - Informações atuais do parser
  @expected - Tipo de token esperado
  @format   - Mensagem a ser formatada
  @...      - Argumentos variádicos utilizados
              na formatação da mensagem de erro

- Objetivo:
Verifica se o tipo do token atual corresponde
ao tipo de @expected.

- Funcionamento:
1. Verifica a correspondência utilizando
NoxParser_match(p, expected, 0).
  Se houver correspondência:
    retorna NOX_BOOL_TRUE.

3. Guarda o token atual em $token
utilizando NoxParser_peek
  Se resultar em NULL: retorna
  NOX_BOOL_FALSE

4. Cria um erro utilizando @format e os
    argumentos variádicos.

5. Registra o erro criado.
6. Retorna NOX_BOOL_FALSE.

- Retorno:
  Booleano (Nox_BooleanType)
  * NOX_BOOL_TRUE
  ! NOX_BOOL_FALSE

- Notas:
  * Não avança a posição do parser.
  * Depende de um registro válido
    (p->errors->registry).
  * A mensagem formatada possui limite
    de 512 bytes.
*/
static inline Nox_BooleanType
  NoxParser_expect(
    NoxObject_parser_info* p,
    Nox_TokenType expected,
    const char* format,
    ...
  ) {
    if (p == NULL) return NOX_BOOL_FALSE;

    if (NoxParser_match(p, expected, 0))
      { return NOX_BOOL_TRUE; }

    if (
      p->errors == NULL ||
      p->errors->registry == NULL
    ) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "PARSER",
        "expect",
        "'%s' corrompido (NULL)\n",
        (p->errors == NULL)
        ? "p->errors"
        : "p->errors->registry"
      );
      return NOX_BOOL_FALSE;
    }

    char msg[512];

    va_list args;
    va_start(args, format);
    vsnprintf(msg, sizeof(msg), format, args);
    va_end(args);

    NoxObject_token* token =
      NoxParser_peek(p, 0);

    if (token == NULL)
      { return NOX_BOOL_FALSE; }

    NoxError_free(
      NoxParser_create_error(
        p,
        NULL,
        NOX_ERROR,
        NOX_ERROR_SYNTAX,
        token->line,
        token->column,
        token->column +
          token->length,
        msg
      )
    );

    return NOX_BOOL_FALSE;
  }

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
    { snprintf(buf, size, "\"%.*s\"", (int)t->length, t->start); }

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
// =======================


/*
--------------------------------
-- AUXILIAR PARSING FUNCTIONS --
--------------------------------
*/

static inline NoxObject_AST_node*
NoxParser_parse_primary_ex(
  NoxObject_parser_info* p,
  const char* expected
);

/*
- Função: NoxParser_get_left_node

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Obter o operando esquerdo de uma expressão, já com
o rótulo de erro "expression".

- Funcionamento:
1. Delega a NoxParser_parse_primary_ex(p,
   "expression").

- Retorno:
  * Ponteiro para o nó AST (NoxObject_AST_node*)
  ! NULL

- Notas:
  * É um atalho; o parsing real está em
    NoxParser_parse_primary_ex.
*/
static inline NoxObject_AST_node*
  NoxParser_get_left_node(NoxObject_parser_info* p)
  { return NoxParser_parse_primary_ex(p, "expression"); }

/*
- Função: NoxParser_get_right_node

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Obter o operando direito de uma expressão, mas só
quando o token imediatamente anterior ao atual é
um operador aritmético.

- Funcionamento:
1. Valida @p. Se inválido: retorna NULL.

2. Verifica se @p->pos > 0 e se o token em
   @p->pos - 1 é um operador
   (+, -, *, / ou %).

3. Se for: chama NoxParser_parse_primary_ex(p,
   "expression") e devolve o nó.

4. Senão: retorna NULL sem consumir tokens.

- Retorno:
  * Ponteiro para o nó AST (NoxObject_AST_node*)
  ! NULL

- Notas:
  * Essa checagem evita interpretar um token solto
    como operando quando não houve operador antes.
  * Usada por NoxParser_parse_factor.
*/
static inline NoxObject_AST_node*
  NoxParser_get_right_node(NoxObject_parser_info* p)
  {
    if (!NoxParser_is_info_valid(p))
      { return NULL; }
    if (p->pos > 0 && 
        p->count > 0 &&
        NoxParser_is_operator(&p->tokens[p->pos-1], 1, 1, 1, 1, 1))
      { NOX_DEBUG_LOG(NOX_DEBUG_INFO,
          "PARSER",
          "parse_primary",
          "OPERATOR; token type=%s | pos=%zu\n",
          NoxDebug_show_token(NoxParser_peek(p, -1)),
          p->pos
        );
        return NoxParser_parse_primary_ex(p, "expression"); }
    return NULL;
  }

/*
- Função: NoxParser_get_ast_operator

- Parâmetros:
  @p        - Informações do parser
  @op       - Saída: operador AST encontrado

- Objetivo:
Traduzir o operador aritmético do token atual para
o operador correspondente na AST.

- Funcionamento:
1. Valida @p e @op; se algum for NULL, retorna
   NOX_BOOL_FALSE.

2. Verifica se o token atual é um dos operadores
   +, -, *, / ou %. Se não: retorna falso.

3. Preenche @op:
   PLUS -> NOX_AST_PLUS, MINUS -> NOX_AST_MINUS,
   STAR -> NOX_AST_MULTIPLY, SLASH -> NOX_AST_DIVIDE,
   PERCENT -> NOX_AST_MODULE.

4. Retorna NOX_BOOL_TRUE.

- Retorno:
  Booleano (Nox_BooleanType)
  * NOX_BOOL_TRUE
  ! NOX_BOOL_FALSE

- Notas:
  * Não avança o parser; quem chama faz isso.
  * PERCENT é traduzido como NOX_AST_MODULE.
*/
static inline Nox_BooleanType
  NoxParser_get_ast_operator
        ( NoxObject_parser_info* p, 
          Nox_ASTOperator* op) {
    NOX_DEBUG_LOG(NOX_DEBUG_VERIFY,
      "PARSER",
      "get_ast_operator",
      "pos=%zu | token=%s | tipo=%s\n",
      (p != NULL) ? p->pos : 0,
      NoxDebug_show_token(
        (p != NULL && p->pos < p->count)
          ? &p->tokens[p->pos] : NULL
      ),
      NoxDebug_token_type_name(
        (p != NULL && p->pos < p->count)
          ? p->tokens[p->pos].type : NOX_EOF_TOKEN
      )
    );
    if (!NoxParser_is_info_valid(p) || op == NULL) 
      { return NOX_BOOL_FALSE; }

    else if (!NoxParser_is_operator(&p->tokens[p->pos], 1, 1, 1, 1, 1))
      { return NOX_BOOL_FALSE; }

    Nox_TokenType t = p->tokens[p->pos].type;

    if (t == NOX_PLUS) *op = NOX_AST_PLUS;
    else if (t == NOX_MINUS) *op = NOX_AST_MINUS;
    else if (t == NOX_STAR) *op = NOX_AST_MULTIPLY;
    else if (t == NOX_SLASH) *op = NOX_AST_DIVIDE;
    else *op = NOX_AST_MODULE;

    return NOX_BOOL_TRUE;
  }

// --------------------------------