#pragma once

#include "../structures/structures.h"

static inline const char* 
  NoxDebug_show_token(const NoxObject_token* t)
  {
  if (t == NULL) return "NULL_TOKEN";
  switch (t->type) {
    case NOX_NEW_LINE:      return "NEW_LINE";
    case NOX_SEMICOLON:     return "SEMICOLON";

    case NOX_PLUS:          return "PLUS";
    case NOX_MINUS:         return "MINUS";
    case NOX_STAR:          return "STAR";
    case NOX_SLASH:         return "SLASH";
    case NOX_PERCENT:       return "PERCENT";

    case NOX_ASSIGN:        return "ASSIGN";
    case NOX_PLUS_ASSIGN:   return "PLUS_ASSIGN";
    case NOX_MINUS_ASSIGN:  return "MINUS_ASSIGN";
    case NOX_STAR_ASSIGN:   return "STAR_ASSIGN";
    case NOX_SLASH_ASSIGN:  return "SLASH_ASSIGN";
    case NOX_PERCENT_ASSIGN:return "PERCENT_ASSIGN";

    case NOX_INCREMENT:     return "INCREMENT";
    case NOX_DECREMENT:     return "DECREMENT";

    case NOX_EQUAL:         return "EQUAL";
    case NOX_NOT_EQUAL:     return "NOT_EQUAL";
    case NOX_LESS:          return "LESS";
    case NOX_LESS_EQUAL:    return "LESS_EQUAL";
    case NOX_GREATER:       return "GREATER";
    case NOX_GREATER_EQUAL: return "GREATER_EQUAL";

    case NOX_LPAREN:        return "LPAREN";
    case NOX_RPAREN:        return "RPAREN";
    case NOX_LBRACE:        return "LBRACE";
    case NOX_RBRACE:        return "RBRACE";
    case NOX_PIPE:          return "PIPE";

    case NOX_LITERAL:       return "LITERAL";
    case NOX_IDENTIFIER:    return "IDENTIFIER";

    case NOX_CONST_MOD:     return "CONST_MOD";

    case NOX_DECL:          return "DECL";
    case NOX_IF:            return "IF";
    case NOX_ELSE:          return "ELSE";
    case NOX_FOR:           return "FOR";
    case NOX_WHILE:         return "WHILE";
    case NOX_RETURN:        return "RETURN";

    case NOX_AND:           return "AND";
    case NOX_OR:            return "OR";
    case NOX_NOT:           return "NOT";

    case NOX_BREAK:         return "BREAK";
    case NOX_CONTINUE:      return "CONTINUE";

    case NOX_EOF_TOKEN:     return "EOF_TOKEN";
    case NOX_INVALID_TOKEN: return "INVALID";
    default:            return "UNKNOWN_TOKEN";
  }
}


static inline const char*
  NoxDebug_show_logical_symbol(const NoxObject_token* t)
{
  if (t == NULL) return "NULL_TOKEN";
  switch (t->type) {
    case NOX_EQUAL:         return "==";
    case NOX_NOT_EQUAL:     return "!=";
    case NOX_LESS:          return "<";
    case NOX_LESS_EQUAL:    return "<=";
    case NOX_GREATER:       return ">";
    case NOX_GREATER_EQUAL: return ">=";
    default:            return "";
  }
}

static inline const char*
  NoxDebug_show_assignment_symbols(const NoxObject_token* t)
{
  if (t == NULL) return "NULL_TOKEN";

  switch(t->type) {
    case NOX_ASSIGN:         return "=";
    case NOX_PLUS_ASSIGN:    return "+=";
    case NOX_MINUS_ASSIGN:   return "-=";
    case NOX_STAR_ASSIGN:    return "*=";
    case NOX_SLASH_ASSIGN:   return "/=";
    case NOX_PERCENT_ASSIGN: return "%%=";
    default:             return "";
  }
}


static inline const char*
  NoxDebug_show_token_type(const NoxObject_token* t) 
{
  if (t == NULL) return "NULL_TOKEN";
  switch (t->literal_type) {
    case NOX_VALUE_NONE:          return "VALUE_NONE";
    case NOX_VALUE_NULL_LITERAL:  return "VALUE_NULL_LITERAL";
    case NOX_VALUE_INT_LITERAL:   return "VALUE_INT_LITERAL";
    case NOX_VALUE_FLOAT_LITERAL: return "VALUE_FLOAT_LITERAL";
    case NOX_VALUE_STRING_LITERAL:return "VALUE_STRING_LITERAL";
    case NOX_VALUE_TRUE:          return "VALUE_TRUE";
    case NOX_VALUE_FALSE:         return "VALUE_FALSE";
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
    case NOX_VALUE_NONE:          return "NONE";
    case NOX_VALUE_INT_LITERAL:   return "INT";
    case NOX_VALUE_FLOAT_LITERAL: return "FLOAT";
    case NOX_VALUE_STRING_LITERAL:return "STR";
    case NOX_VALUE_TRUE:          return "TRUE";
    case NOX_VALUE_FALSE:         return "FALSE";
    case NOX_VALUE_NULL_LITERAL:  return "NULL";
    default:                  return "UNKNOWN";
  }
}

static inline const char*
NoxDebug_literal_type_name_lower(Nox_TokenLiteralType type) {
  switch (type) {
    case NOX_VALUE_NONE:          return "none";
    case NOX_VALUE_INT_LITERAL:   return "int";
    case NOX_VALUE_FLOAT_LITERAL: return "float";
    case NOX_VALUE_STRING_LITERAL:return "str";
    case NOX_VALUE_TRUE:          return "true";
    case NOX_VALUE_FALSE:         return "false";
    case NOX_VALUE_NULL_LITERAL:  return "null";
    default:                  return "unknown";
  }
}