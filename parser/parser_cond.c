#include "parser_aux.h"

#include "../structures/structures.h"
#include "../structures/ast_structures.h"

#include "../aux_files/globals.h"

#include "parser_expr.h"
#include "parser_cond.h"

#include "parser_block.h"

/*========================================
====            COMPARISON            ====
========================================*/
NoxObject_AST_node* NoxParser_parse_comparison
  (NoxObject_parser_info* p) {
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


/*=========================================
====               UNARY               ====
=========================================*/
NoxObject_AST_node*
  NoxParser_parse_unary
  (NoxObject_parser_info* p) {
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

/*=========================================
====            LOGICAL AND            ====
=========================================*/
NoxObject_AST_node* NoxParser_parse_logical_and
  (NoxObject_parser_info* p) {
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

/*========================================
====            LOGICAL OR            ====
========================================*/
NoxObject_AST_node* NoxParser_parse_logical_or
  (NoxObject_parser_info* p) {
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

/*========================================
====               JUMP               ====
========================================*/
NoxObject_AST_node* NoxParser_parse_jump
  (NoxObject_parser_info* p) {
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

/*========================================
====            AST COPIER            ====
========================================*/
Nox_BooleanType NoxParser_ast_copier
  (void* dest, const void* src) {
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

      if (!NoxParser_ast_copier(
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
        !NoxParser_ast_copier(
          (void*)&d->data.binary.left,
          (void*)&s->data.binary.left
        ) ||
        !NoxParser_ast_copier(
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
          NoxParser_ast_copier,
          NoxParser_ast_destructor,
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
        !NoxParser_ast_copier(
          (void*)&d->data.assignment.identifier,
          (void*)&s->data.assignment.identifier
        ) ||
        !NoxParser_ast_copier(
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
        !NoxParser_ast_copier(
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
          NoxParser_ast_copier,
          NoxParser_ast_destructor,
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
          NoxParser_ast_copier,
          NoxParser_ast_destructor,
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
        !NoxParser_ast_copier(
          (void*)&d->data.while_statement.condition,
          (void*)&s->data.while_statement.condition
        )
      ) {
        NoxParser_ast_free(d);
        return NOX_BOOL_FALSE;
      }

      NoxObject_dynamic_array* body = NoxDynaArr_create(
          sizeof(NoxObject_AST_node*),
          NoxParser_ast_copier,
          NoxParser_ast_destructor,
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

/*========================================
====          AST DESTRUCTOR          ====
========================================*/
void NoxParser_ast_destructor
  (void* element) {
  if (element == NULL) return;

  NoxParser_ast_free(*(NoxObject_AST_node**)element);
}

/*=========================================
====             CONDITION             ====
=========================================*/
NoxObject_AST_node* NoxParser_parse_condition
  (NoxObject_parser_info* p) {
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
        NoxParser_ast_copier,
        NoxParser_ast_destructor,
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

/*=========================================
====               WHILE               ====
=========================================*/
NoxObject_AST_node* NoxParser_parse_while
  (NoxObject_parser_info* p) {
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