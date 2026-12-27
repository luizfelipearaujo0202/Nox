#include "parser_aux.h"

#include "../structures/structures.h"
#include "../structures/ast_structures.h"

#include "../aux_files/globals.h"

#include "parser_aux.h"
#include "parser_expr.h"
#include "parser_cond.h"
#include "parser_control.h"
#include "parser_flow.h"

/*=========================================
====              GETTERS              ====
=========================================*/

NoxObject_AST_node* NoxParser_get_left_node
  (NoxObject_parser_info* p)
  { return NoxParser_parse_primary_ex(p, "expression"); }


NoxObject_AST_node* NoxParser_get_right_node
  (NoxObject_parser_info* p) {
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

Nox_BooleanType NoxParser_get_ast_operator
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
        ? p->tokens[p->pos].type : NOX_TOKEN_EOF
    )
  );
  if (!NoxParser_is_info_valid(p) || op == NULL) 
    { return NOX_BOOL_FALSE; }

  else if (!NoxParser_is_operator(&p->tokens[p->pos], 1, 1, 1, 1, 1))
    { return NOX_BOOL_FALSE; }

  Nox_TokenType t = p->tokens[p->pos].type;

  if (t == NOX_TOKEN_PLUS) *op = NOX_AST_OP_PLUS;
  else if (t == NOX_TOKEN_MINUS) *op = NOX_AST_OP_MINUS;
  else if (t == NOX_TOKEN_STAR) *op = NOX_AST_OP_MULTIPLY;
  else if (t == NOX_TOKEN_SLASH) *op = NOX_AST_OP_DIVIDE;
  else *op = NOX_AST_OP_MODULE;

  return NOX_BOOL_TRUE;
}

/*========================================
====            PRIMARY EX            ====
========================================*/

NoxObject_AST_node*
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
      "token atual: %s | pos: %zu\n",
      NoxDebug_show_token(current), 
      p->pos
    );

    if (current->type == NOX_TOKEN_LITERAL) {
      // literal value
      node->type = NOX_AST_LITERAL;
    }
    else if (current->type == NOX_TOKEN_IDENTIFIER) {
      // variable
      node->type = NOX_AST_IDENTIFIER;
    }
    else if (current->type == NOX_TOKEN_IF) {
      // condition
      NOX_MEM_FREE(node);
      node = NoxParser_parse_if(p);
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
    else if (current->type == NOX_TOKEN_WHILE) {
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
    else if (current->type == NOX_TOKEN_LPAREN) {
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
          NOX_TOKEN_RPAREN,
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
      current->type == NOX_TOKEN_MINUS &&
      (
        NoxParser_match(p, NOX_TOKEN_LITERAL, 1) ||
        NoxParser_match(p, NOX_TOKEN_IDENTIFIER, 1)
      )
    ) {
      const NoxObject_token* next =
        NoxParser_peek(p, 1);

      if (next != NULL && 
          next->type == NOX_TOKEN_LITERAL &&
          ( 
            next->literal_type == NOX_TOKEN_LIT_INT ||
            next->literal_type == NOX_TOKEN_LIT_FLOAT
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
               next->type == NOX_TOKEN_IDENTIFIER)
      {
        // Mounts node completely and returns
        NoxObject_token* t =
          NoxParser_peek(p, 0);

        /* consumes operator */
        NoxParser_advance(p, 1);

        t->length += next->length;
        t->literal_type = next->literal_type;

        node->type = NOX_AST_UNARY;
        node->data.token = t;

        node->data.unary.token = t;
        node->data.unary.operand = NOX_AST_OP_MINUS;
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
              anchor->type == NOX_TOKEN_NEW_LINE ||
              anchor->type == NOX_TOKEN_EOF)
          {
            anchor = current;
            steps = 1;
          }

          NoxParser_advance(p, steps);

          int c_start = anchor->column;
          int c_end = anchor->column + anchor->length;

          // The literal token holds only the content; highlight the quotes too.
          if (
            anchor->type == NOX_TOKEN_LITERAL &&
            anchor->literal_type == NOX_TOKEN_LIT_STRING
          ) {
            c_start -= 1;
            c_end += 1;
          }

          while (
            !NoxParser_match(p, NOX_TOKEN_EOF, 0) &&
            !NoxParser_match(p, NOX_TOKEN_NEW_LINE, 0) &&
            !NoxParser_match(p, NOX_TOKEN_SEMICOLON, 0)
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
              "unexpected expression after \"-\""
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
          (current->type == NOX_TOKEN_NEW_LINE ||
           current->type == NOX_TOKEN_EOF)) {
        NoxObject_token* prev = NoxParser_peek(p, -1);
        if (prev != NULL &&
            prev->type != NOX_TOKEN_NEW_LINE &&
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


/*========================================
====              FACTOR              ====
========================================*/
NoxObject_AST_node*
  NoxParser_parse_factor
  (NoxObject_parser_info* p) {
  if (!NoxParser_is_info_valid(p))
    { return NULL; }

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "PARSER",
    "parse_factor",
    "pos=%zu | count=%zu\n",
    p->pos, p->count
  );

  NoxObject_AST_node* left = NoxParser_get_left_node(p);
  if (left == NULL) { 
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "PARSER",
      "parse_factor",
      "left = NULL\n"
    );
    return NULL;
  }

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
    { op = NOX_AST_OP_MULTIPLY; }
    else if (
      NoxParser_is_operator(current, 0, 0, 0, 1, 0)
    )
    { op = NOX_AST_OP_DIVIDE; }
    else {op = NOX_AST_OP_MODULE;}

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
        " | start=%s | line=%zu | column=%zu | len=%zu",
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
    if (right == NULL) { 
      NoxParser_ast_free(left);
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "PARSER",
        "parse_factor",
        "right = NULL\n"
      );
      return NULL;
    }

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



/*========================================
====            EXPRESSION            ====
========================================*/
NoxObject_AST_node*
  NoxParser_parse_expression
  (NoxObject_parser_info* p) {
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


/*========================================
====              INCDEC              ====
========================================*/
NoxObject_AST_node*
  NoxParser_parse_incdec
  (NoxObject_parser_info* p) {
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

  if (NoxParser_match(p, NOX_TOKEN_IDENTIFIER, 0)) 
    { incdec_after = NOX_BOOL_TRUE; }
  else if (
    !NoxParser_match(p, NOX_TOKEN_INCREMENT, 0) &&
    !NoxParser_match(p, NOX_TOKEN_DECREMENT, 0)
  ) { // Current expression doesn't have increment
      // or decrement token
      return NULL; }
  else
    { has_incdec = NOX_BOOL_TRUE; }

  if (
    incdec_after &&
    (
      NoxParser_match(p, NOX_TOKEN_INCREMENT, 1) ||
      NoxParser_match(p, NOX_TOKEN_DECREMENT, 1)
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
      !NoxParser_match(p, NOX_TOKEN_IDENTIFIER, 0) &&
      !NoxParser_match(p, NOX_TOKEN_IDENTIFIER, 1)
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
      .type = NOX_TOKEN_LITERAL,
      .literal_type = NOX_TOKEN_LIT_INT,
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
    (operation->type == NOX_TOKEN_INCREMENT) 
    ? NOX_AST_OP_PLUS : NOX_AST_OP_MINUS;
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
  node->data.assignment.type = NOX_TYPE_NONE;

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