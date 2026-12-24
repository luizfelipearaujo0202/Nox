#pragma once

#include "parser_aux.h"
#include "parser_cond.h"

#include "../structures/structures.h"
#include "../structures/ast_structures.h"

#include "../aux_files/globals.h"

static inline NoxObject_AST_node*
  NoxParser_parse_primary_ex(
    NoxObject_parser_info* p,
    const char* expected
  );

/*
- Função: NoxParser_parse_decl

- Parâmetros:
  @p        - Informações do parser

- Objetivo:
Analisar e construir uma declaração
incompleta de uma variável.
*/

static inline NoxObject_AST_node*
  NoxParser_parse_decl(
    NoxObject_parser_info* p
  ) {
  if (!NoxParser_is_info_valid(p))
    { return NULL; }

  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "PARSER",
    "parse_decl",
    "Iniciado\n"
  );

  if (NoxParser_peek(p, 0)->type != NOX_DECL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "PARSER",
      "parse_decl",
      "token não é compatível com a função chamada\n"
    );

    return NULL;
  }

  NoxParser_advance(p, 1); // consumes "decl"

  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "PARSER",
    "parse_decl",
    "consuming identifier\n"
  );

  Nox_BooleanType is_const = NOX_BOOL_FALSE;

  NoxObject_token* mod_token =
    NoxParser_peek(p, 0);

  if (mod_token != NULL &&
      mod_token->type == NOX_CONST_MOD) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_INFO,
      "PARSER",
      "parse_decl",
      "constant detected: mod_token type=%s\n",
      NoxDebug_show_token(mod_token)
    );

    is_const = NOX_BOOL_TRUE;

    NoxParser_advance(p, 1);
  }

  // Consuming identifier
  NoxObject_AST_node* ident =
    NoxParser_parse_primary_ex(p, "identifier");

  if (ident == NULL) 
    { NOX_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "PARSER",
        "parse_decl",
        "error while consuming identifier\n"
      );
      return NULL; }

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_decl",
    "identifier=%s\n",
    NoxDebug_show_ast_type(ident)
  );

  NoxParser_jump_newlines(p);

  Nox_ValueType decl_type = NOX_NONE_VALUE;
  if (NoxParser_expect(p, NOX_PIPE, "expected \"|\"")) {
    const NoxObject_token* t =
      NoxParser_advance(p, 1);

    if (t == NULL)
      { NoxParser_ast_free(ident);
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
          "cannot declare a variable with fixed type null"
        );

      NoxError_free(e);
      NoxParser_ast_free(ident);
      return NULL;
    }

    NoxParser_jump_newlines(p);

    if (!NoxParser_expect(
      p, 
      NOX_IDENTIFIER, 
      "invalid type '%.*s'",
      t->length, t->start))
    { NoxParser_ast_free(ident); 
      return NULL; }
    char* key = (char*)NOX_MEM_ALLOC(t->length + 1);
    if (key == NULL)
      { NoxParser_ast_free(ident); return NULL; }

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
          "unknown type \"%s\"",
          key
        );

      NoxError_free(e);
      NoxParser_ast_free(ident);
      NOX_MEM_FREE(key);
      return NULL;
    }

    NOX_MEM_FREE(key);
    NoxParser_advance(p, 1);

    NoxParser_jump_newlines(p);

    if (!NoxParser_expect(
      p,
      NOX_PIPE,
      "expected \"|\""
    )) {
      NoxParser_ast_free(ident); 
      return NULL; 
    }

    NoxParser_advance(p, 1);
  }

  NoxParser_jump_newlines(p);

  // Value token creation
  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "PARSER",
    "parse_decl",
    "alocando value token\n"
  );

  NoxObject_token* value_token = (NoxObject_token*)\
    NOX_MEM_ALLOC(sizeof(NoxObject_token));

  if (value_token == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "PARSER",
      "parse_decl",
      "falha ao alocar value_token\n"
    );

    NoxParser_ast_free(ident);
    return NULL;
  }

  value_token->column = 0;
  value_token->length = 0;
  value_token->line = 0;

  value_token->literal_type = NOX_VALUE_NONE;
  value_token->type = NOX_LITERAL;

  value_token->start = NULL;

  // Value node creation
  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "PARSER",
    "parse_decl",
    "alocando value node\n"
  );
  NoxObject_AST_node* value_node = (NoxObject_AST_node*) \
    NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));

  if (value_node == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "PARSER",
      "parse_decl",
      "falha ao alocar value_node\n"
    );

    NoxParser_ast_free(ident);

    NOX_MEM_FREE(value_token);
    return NULL; 
  }

  value_node->type = NOX_AST_LITERAL;
  value_node->data.token = value_token;

  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "PARSER",
    "parse_decl",
    "alocando node\n"
  );
  NoxObject_AST_node* node = (NoxObject_AST_node*) \
    NOX_MEM_ALLOC(sizeof(NoxObject_AST_node));

  if (node == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "PARSER",
      "parse_decl",
      "falha ao alocar node\n"
    );

    NoxParser_ast_free(ident);
    NoxParser_ast_free(value_node);
    return NULL; 
  }

  node->type = NOX_AST_ASSIGNMENT;

  node->data.assignment.is_constant = is_const;
  node->data.assignment.is_declaration = NOX_BOOL_TRUE;

  node->data.assignment.identifier = ident;
  node->data.assignment.value = value_node;

  node->data.assignment.explicit_type 
    = NOX_BOOL_TRUE;
  node->data.assignment.type = decl_type;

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
        NOX_DEBUG_FATAL,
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
      NOX_DEBUG_FATAL,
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
      NOX_DEBUG_FATAL,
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
      NOX_DEBUG_FATAL,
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
      NOX_DEBUG_FATAL,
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
      NOX_DEBUG_FATAL,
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

  node->data.assignment.is_declaration = NOX_BOOL_FALSE;
  node->data.assignment.is_constant = NOX_BOOL_FALSE;

  node->data.assignment.identifier = key;
  node->data.assignment.value = value_node;

  node->data.assignment.explicit_type 
    = NOX_BOOL_FALSE;
  node->data.assignment.type = NOX_NONE_VALUE;

  return node;
}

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
static inline NoxObject_AST_node*
  NoxParser_parse_assignment(NoxObject_parser_info* p) 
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
      "parse_assignment",
      "operação de atribuição composta detectada\n"
    );

    NOX_DEBUG_LOG(
      NOX_DEBUG_TRACE,
      "PARSER",
      "parse_assignment",
      "iniciando 'parse_compound_assignment'\n"
    );

    return NoxParser_parse_compound_assignment(p);
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "PARSER",
    "parse_assignment",
    "consuming identifier\n"
  );

  NoxObject_token* mod_token =
    NoxParser_peek(p, 0);

  Nox_BooleanType is_const = NOX_BOOL_FALSE;

  if (mod_token != NULL && 
      mod_token->type == NOX_CONST_MOD) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_INFO,
      "PARSER",
      "parse_assignment",
      "constant detected: mod_token type=%s\n",
      NoxDebug_show_token(mod_token)
    );

    is_const = NOX_BOOL_TRUE;

    NoxParser_advance(p, 1);
  }

  NoxObject_AST_node* identifier =
    NoxParser_parse_primary_ex(p, "identifier");

  if (identifier == NULL) 
    { NOX_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "PARSER",
        "parse_assignment",
        "error while consuming identifier\n"
      );
      return NULL; }

  const NoxObject_token* debug_identifier_token =
      NoxParser_peek(p, -1);
  NOX_DEBUG_LOG(NOX_DEBUG_VERIFY | NOX_DEBUG_INFO,
    "PARSER",
    "parse_assignment",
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
          "cannot declare a variable with fixed type null"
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
          "unknown type \"%s\"",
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
      "expected \"|\""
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
    "parse_assignment",
    "consuming assign\n"
  );
  if (!NoxParser_match(p,NOX_ASSIGN, 0)) {
    NOX_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "PARSER",
        "parse_assignment",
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
        "expected \"=\", found \"%s\"",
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
    "parse_assignment",
    "assign ('=') consumed\n"
  );
  

  NoxParser_jump_newlines(p);

  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "PARSER",
    "parse_assignment",
    "consuming value\n"
  );
  NoxObject_AST_node* value =
    NoxParser_parse_logical_or(p);
  if (value == NULL) {
    NOX_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "PARSER",
        "parse_assignment",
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
      "parse_assignment",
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
  node->data.assignment.is_declaration = NOX_BOOL_FALSE;
  node->data.assignment.is_constant = is_const;

  node->data.assignment.identifier = identifier;
  node->data.assignment.value = value;

  node->data.assignment.explicit_type = explicit_t;
  node->data.assignment.type = decl_type;
  return node;
}