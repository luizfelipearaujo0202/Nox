#pragma once

#include "../structures/structures.h"

static inline const char* 
  NoxDebug_show_token(const NoxObject_token* t)
  {
  if (t == NULL) return "NULL_TOKEN";
  switch (t->type) {
    case NOX_TOKEN_NEW_LINE:      return "NEW_LINE";
    case NOX_TOKEN_SEMICOLON:     return "SEMICOLON";

    case NOX_TOKEN_PLUS:          return "PLUS";
    case NOX_TOKEN_MINUS:         return "MINUS";
    case NOX_TOKEN_STAR:          return "STAR";
    case NOX_TOKEN_SLASH:         return "SLASH";
    case NOX_TOKEN_PERCENT:       return "PERCENT";

    case NOX_TOKEN_ASSIGN:        return "ASSIGN";
    case NOX_TOKEN_PLUS_ASSIGN:   return "PLUS_ASSIGN";
    case NOX_TOKEN_MINUS_ASSIGN:  return "MINUS_ASSIGN";
    case NOX_TOKEN_STAR_ASSIGN:   return "STAR_ASSIGN";
    case NOX_TOKEN_SLASH_ASSIGN:  return "SLASH_ASSIGN";
    case NOX_TOKEN_PERCENT_ASSIGN:return "PERCENT_ASSIGN";

    case NOX_TOKEN_INCREMENT:     return "INCREMENT";
    case NOX_TOKEN_DECREMENT:     return "DECREMENT";

    case NOX_TOKEN_EQUAL:         return "EQUAL";
    case NOX_TOKEN_NOT_EQUAL:     return "NOT_EQUAL";
    case NOX_TOKEN_LESS:          return "LESS";
    case NOX_TOKEN_LESS_EQUAL:    return "LESS_EQUAL";
    case NOX_TOKEN_GREATER:       return "GREATER";
    case NOX_TOKEN_GREATER_EQUAL: return "GREATER_EQUAL";

    case NOX_TOKEN_LPAREN:        return "LPAREN";
    case NOX_TOKEN_RPAREN:        return "RPAREN";
    case NOX_TOKEN_LBRACE:        return "LBRACE";
    case NOX_TOKEN_RBRACE:        return "RBRACE";
    case NOX_TOKEN_PIPE:          return "PIPE";

    case NOX_TOKEN_LITERAL:       return "LITERAL";
    case NOX_TOKEN_IDENTIFIER:    return "IDENTIFIER";

    case NOX_TOKEN_CONST_MOD:     return "CONST_MOD";

    case NOX_TOKEN_DECL:          return "DECL";
    case NOX_TOKEN_IF:            return "IF";
    case NOX_TOKEN_ELSE:          return "ELSE";
    case NOX_TOKEN_FOR:           return "FOR";
    case NOX_TOKEN_WHILE:         return "WHILE";
    case NOX_TOKEN_RETURN:        return "RETURN";

    case NOX_TOKEN_AND:           return "AND";
    case NOX_TOKEN_OR:            return "OR";
    case NOX_TOKEN_NOT:           return "NOT";

    case NOX_TOKEN_BREAK:         return "BREAK";
    case NOX_TOKEN_CONTINUE:      return "CONTINUE";

    case NOX_TOKEN_EOF:     return "EOF_TOKEN";
    case NOX_TOKEN_INVALID: return "INVALID";
    default:            return "UNKNOWN_TOKEN";
  }
}


static inline const char*
  NoxDebug_show_logical_symbol(const NoxObject_token* t)
{
  if (t == NULL) return "NULL_TOKEN";
  switch (t->type) {
    case NOX_TOKEN_EQUAL:         return "==";
    case NOX_TOKEN_NOT_EQUAL:     return "!=";
    case NOX_TOKEN_LESS:          return "<";
    case NOX_TOKEN_LESS_EQUAL:    return "<=";
    case NOX_TOKEN_GREATER:       return ">";
    case NOX_TOKEN_GREATER_EQUAL: return ">=";
    default:            return "";
  }
}

static inline const char*
  NoxDebug_show_assignment_symbols(const NoxObject_token* t)
{
  if (t == NULL) return "NULL_TOKEN";

  switch(t->type) {
    case NOX_TOKEN_ASSIGN:         return "=";
    case NOX_TOKEN_PLUS_ASSIGN:    return "+=";
    case NOX_TOKEN_MINUS_ASSIGN:   return "-=";
    case NOX_TOKEN_STAR_ASSIGN:    return "*=";
    case NOX_TOKEN_SLASH_ASSIGN:   return "/=";
    case NOX_TOKEN_PERCENT_ASSIGN: return "%%=";
    default:             return "";
  }
}


static inline const char*
  NoxDebug_show_token_type(const NoxObject_token* t) 
{
  if (t == NULL) return "NULL_TOKEN";
  switch (t->literal_type) {
    case NOX_TOKEN_LIT_NONE:          return "VALUE_NONE";
    case NOX_TOKEN_LIT_NULL:  return "VALUE_NULL_LITERAL";
    case NOX_TOKEN_LIT_INT:   return "VALUE_INT_LITERAL";
    case NOX_TOKEN_LIT_FLOAT: return "VALUE_FLOAT_LITERAL";
    case NOX_TOKEN_LIT_STRING:return "VALUE_STRING_LITERAL";
    case NOX_TOKEN_LIT_TRUE:          return "VALUE_TRUE";
    case NOX_TOKEN_LIT_FALSE:         return "VALUE_FALSE";
    default:                  return "UNKNOWN_TYPE";
  }
}

static inline const char*
NoxDebug_token_type_name(Nox_TokenType type) {
  NoxObject_token t = {.type = type};
  return NoxDebug_show_token(&t);
}

static inline const char*
NoxDebug_literal_type_name(Nox_TokenLiteralType type) {
  switch (type) {
    case NOX_TOKEN_LIT_NONE:          return "NONE";
    case NOX_TOKEN_LIT_INT:   return "INT";
    case NOX_TOKEN_LIT_FLOAT: return "FLOAT";
    case NOX_TOKEN_LIT_STRING:return "STR";
    case NOX_TOKEN_LIT_TRUE:          return "TRUE";
    case NOX_TOKEN_LIT_FALSE:         return "FALSE";
    case NOX_TOKEN_LIT_NULL:  return "NULL";
    default:                  return "UNKNOWN";
  }
}

static inline const char*
NoxDebug_literal_type_name_lower(Nox_TokenLiteralType type) {
  switch (type) {
    case NOX_TOKEN_LIT_NONE:          return "none";
    case NOX_TOKEN_LIT_INT:   return "int";
    case NOX_TOKEN_LIT_FLOAT: return "float";
    case NOX_TOKEN_LIT_STRING:return "str";
    case NOX_TOKEN_LIT_TRUE:          return "true";
    case NOX_TOKEN_LIT_FALSE:         return "false";
    case NOX_TOKEN_LIT_NULL:  return "null";
    default:                  return "unknown";
  }
}