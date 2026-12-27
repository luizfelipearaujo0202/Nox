#pragma once

#include "../structures/structures.h"
#include "../error/error_registry.h"

#include <ctype.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>

// lexer.h

typedef struct NoxObject_lexer_position {
  const char* filename;
  const char* source;

  size_t line;
  size_t column;

  size_t pos;

  NoxObject_error_context* errors;
  Nox_BooleanType diagnostic;
} NoxObject_lexer_position;

static inline NoxObject_token NoxLexer_next(NoxObject_lexer_position* p) {
  if (p == NULL || p->source == NULL || p->errors == NULL)
  { return (NoxObject_token){.type = NOX_TOKEN_INVALID}; }

  /* Skip whitespace and // line comments before producing the next token. */
  for (;;) {
    while (
      p->source[p->pos] == ' ' ||
      p->source[p->pos] == '\t'
    ) { p->column++; p->pos++; }

    /* Comentário de linha: antes era lido como SLASH e quebrava o parse;
       agora consumimos até NOX_TOKEN_NEW_LINE/EOF, mantendo a quebra para o lexer. */
    if (p->source[p->pos] == '/' &&
        p->source[p->pos + 1] == '/') {
      while (p->source[p->pos] != '\0' &&
             p->source[p->pos] != '\n' &&
             !(p->source[p->pos] == '\r' &&
               p->source[p->pos + 1] == '\n') &&
             p->source[p->pos] != '\r') {
        p->pos++;
        p->column++;
      }
      continue;
    }

    // Block comments are skipped like whitespace; line counters stay in sync.
    if (p->source[p->pos] == '/' &&
        p->source[p->pos + 1] == '*') {
      p->pos += 2;
      p->column += 2;
      while (p->source[p->pos] != '\0' &&
             !(p->source[p->pos] == '*' &&
               p->source[p->pos + 1] == '/')) {
        if (p->source[p->pos] == '\n') {
          p->line++;
          p->column = 1;
        }
        else {
          p->column++;
        }
        p->pos++;
      }
      if (p->source[p->pos] != '\0') {
        p->pos += 2;
        p->column += 2;
      }
      else {
        NoxObject_token t;
        memset(&t, 0, sizeof(t));

        NoxObject_error* e =
          NoxError_create(
            p->filename,
            NOX_ERROR_LEXER,
            NOX_ERROR,
            "unterminated \"/*\" comment",
            p->line,
            p->column,
            0,
            NULL
        );

        if (e == NULL) {
          NOX_DEBUG_LOG(
            NOX_DEBUG_ERROR, "LEXER",
            "next", "criação do erro falhou\n"
          );
        }

        else if (!NoxError_register(
            p->errors->registry,
            e
          )) {
          NOX_DEBUG_LOG(
            NOX_DEBUG_ERROR, "LEXER",
            "next", "criação do registro falhou\n"
          );
        }

        NoxError_free(e);
        return t;
      }
      continue;
    }

    break;
  }

  char c = p->source[p->pos];

  NoxObject_token t;
  t.start = &p->source[p->pos];
  t.length = 1;

  t.line = p->line;
  t.column = p->column;

  t.type = NOX_TOKEN_INVALID;
  t.literal_type = NOX_TOKEN_LIT_NONE;

  if (c == '\n') {
    t.type = NOX_TOKEN_NEW_LINE;
    p->line++;
    p->column = 1;
    p->pos++;
    return t;
  }
  else if (c == '\r' && p->source[p->pos + 1] == '\n') {
    /* CRLF consumes two source bytes but represents one newline token. */
    t.type = NOX_TOKEN_NEW_LINE;
    t.length = 2;
    p->line++;
    p->column = 1;
    p->pos += 2;
    return t;
  }
  else if (c == '\r') {
    /* Treat a lone carriage return as a newline instead of an invalid token. */
    t.type = NOX_TOKEN_NEW_LINE;
    p->line++;
    p->column = 1;
    p->pos++;
    return t;
  }

  else if (c == ';') {
    t.type = NOX_TOKEN_SEMICOLON;
    // Doesn't jump line; it's a separator
    p->column++;
    p->pos++;
    return t;
  }

  else if (c == '+') {
    p->pos++;
    p->column++;

    if (p->source[p->pos] == '+') {
      t.type = NOX_TOKEN_INCREMENT;
      p->pos++;
      p->column++;
    }
    else if (p->source[p->pos] == '=') {
      t.type = NOX_TOKEN_PLUS_ASSIGN;
      p->pos++;
      p->column++;
    }
    else {
      t.type = NOX_TOKEN_PLUS;
    }
  }
  else if (c == '-') {
    p->pos++;
    p->column++;

    if (p->source[p->pos] == '-') {
      t.type = NOX_TOKEN_DECREMENT;
      p->pos++;
      p->column++;
    }
    else if (p->source[p->pos] == '=') {
      t.type = NOX_TOKEN_MINUS_ASSIGN;
      p->pos++;
      p->column++;
    }
    else {
      t.type = NOX_TOKEN_MINUS;
    }
  }
  else if (c == '*') {
    p->pos++;
    p->column++;

    if (p->source[p->pos] == '=') {
      t.type = NOX_TOKEN_STAR_ASSIGN;
      p->pos++;
      p->column++;
    }
    else {
      t.type = NOX_TOKEN_STAR;
    }
  }
  else if (c == '/') {
    p->pos++;
    p->column++;

    if (p->source[p->pos] == '=') {
      t.type = NOX_TOKEN_SLASH_ASSIGN;
      p->pos++;
      p->column++;
    }
    else {
      t.type = NOX_TOKEN_SLASH;
    }
  }
  else if (c == '%') {
    p->pos++;
    p->column++;

    if (p->source[p->pos] == '=') {
      t.type = NOX_TOKEN_PERCENT_ASSIGN;
      p->pos++;
      p->column++;
    }
    else {
      t.type = NOX_TOKEN_PERCENT;
    }
  }


  else if (c == '=') {
    p->pos++;
    p->column++;

    if (p->source[p->pos] == '=') {
      t.type = NOX_TOKEN_EQUAL;
      p->pos++;
      p->column++;
    } else {
      t.type = NOX_TOKEN_ASSIGN;
    }
  }
  else if (c == '!') {
    p->pos++;
    p->column++;

    if (p->source[p->pos] == '=') {
      t.type = NOX_TOKEN_NOT_EQUAL;
      p->pos++;
      p->column++;
    } else {
      // ! -> suggests 'not'
      t.type = NOX_TOKEN_INVALID;
      t.literal_type = NOX_TOKEN_LIT_NONE;

      t.length = 1;
      char msg[256];
      snprintf(msg, sizeof(msg),
        "invalid token \"%.*s\"; did you mean \"not\"?",
        (int)t.length, t.start
      );

      NoxObject_error* e =
        NoxError_create(
          p->filename,
          NOX_ERROR_LEXER,
          NOX_ERROR,
          msg,
          t.line,
          t.column,
          t.column + t.length,
          NULL
      );

      if (e == NULL) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR, "LEXER",
          "next", "criação do erro falhou\n"
        );
        return t;
      }

      else if (!NoxError_register(
          p->errors->registry,
          e
        )) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR, "LEXER",
          "next", "criação do registro falhou\n"
        );
      }

      NoxError_free(e);
      return t;
    }
  }
  else if (c == '<') {
    p->pos++;
    p->column++;

    if (p->source[p->pos] == '=') {
      t.type = NOX_TOKEN_LESS_EQUAL;
      p->pos++;
      p->column++;
    } else {
      t.type = NOX_TOKEN_LESS;
    }
  }
  else if (c == '>') {
    p->pos++;
    p->column++;

    if (p->source[p->pos] == '=') {
      t.type = NOX_TOKEN_GREATER_EQUAL;
      p->pos++;
      p->column++;
    } else {
      t.type = NOX_TOKEN_GREATER;
    }
  }


  else if (c == '(') {
    t.type = NOX_TOKEN_LPAREN;
    p->pos++;
    p->column++;
  }
  else if (c == ')') {
    t.type = NOX_TOKEN_RPAREN;
    p->pos++;
    p->column++;
  }
  else if (c == '{') {
    t.type = NOX_TOKEN_LBRACE;
    p->pos++;
    p->column++;
  }
  else if (c == '}') {
    t.type = NOX_TOKEN_RBRACE;
    p->pos++;
    p->column++;
  }
  else if (c == '|') {
    p->pos++;
    p->column++;

    if (p->source[p->pos] == '|') {
      p->pos++;
      p->column++;

      // || -> suggests 'or'
      t.type = NOX_TOKEN_INVALID;
      t.literal_type = NOX_TOKEN_LIT_NONE;

      t.length = 2;
      char msg[256];
      snprintf(msg, sizeof(msg),
        "invalid token \"%.*s\"; did you mean \"or\"?",
        (int)t.length, t.start
      );

      NoxObject_error* e =
        NoxError_create(
          p->filename,
          NOX_ERROR_LEXER,
          NOX_ERROR,
          msg,  
          t.line,
          t.column,
          t.column + t.length,
          NULL
      );

      if (e == NULL) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR, "LEXER",
          "next", "criação do erro falhou\n"
        );

        return t;
      }

      else if (!NoxError_register(
          p->errors->registry,
          e
        )) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR, "LEXER",
          "next", "criação do registro falhou\n"
        );
      }

      NoxError_free(e);
      return t;
    }
    else {
      t.type = NOX_TOKEN_PIPE;
    }
  }

  else if (c == '&' && p->source[p->pos + 1] == '&')
  { // && -> suggest 'and'
    t.type = NOX_TOKEN_INVALID;
    t.literal_type = NOX_TOKEN_LIT_NONE;

    p->pos += 2;
    p->column += 2;

    t.length = 2;
    char msg[256];
    snprintf(msg, sizeof(msg),
      "invalid token \"%.*s\"; did you mean \"and\"?",
      (int)t.length, t.start
    );

    NoxObject_error* e =
      NoxError_create(
        p->filename,
        NOX_ERROR_LEXER,
        NOX_ERROR,
        msg,
        t.line,
        t.column,
        t.column + t.length,
        NULL
    );

    if (e == NULL) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR, "LEXER",
        "next", "criação do erro falhou\n"
      );

      return t;
    }

    else if (!NoxError_register(
        p->errors->registry,
        e
      )) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR, "LEXER",
        "next", "criação do registro falhou\n"
      );
    }

    NoxError_free(e);
    return t;
  }


  else if (isdigit((unsigned char)c)) {
    t.type = NOX_TOKEN_LITERAL;
    t.literal_type = NOX_TOKEN_LIT_INT;
    int has_dot = 0;
    int has_exp = 0;

    while (p->source[p->pos] != '\0') {
      unsigned char nc = (unsigned char)p->source[p->pos];

      if (isdigit(nc)) {
        p->pos++;
        p->column++;
        continue;
      }

      else if (p->source[p->pos] == '.' &&
                !has_dot && !has_exp &&
                isdigit((unsigned char)p->source[p->pos + 1])) {
        /* Only consume '.' as decimal point when followed by a digit. */
        has_dot = 1;
        t.literal_type = NOX_TOKEN_LIT_FLOAT;
        p->pos++;
        p->column++;
        continue;
      } else if (p->source[p->pos] == '.') {
        t.length = &p->source[p->pos] - t.start;
        char msg[256];
        snprintf(msg, sizeof(msg),
          "multiple decimal points in numeric literal \"%.*s\"",
          (int)t.length, t.start
        );

        NoxObject_error* e =
          NoxError_create(
            p->filename,
            NOX_ERROR_LEXER,
            NOX_ERROR,
            msg,
            t.line,
            t.column,
            t.column + t.length,
            NULL
        );

        if (e == NULL)
          {
            NOX_DEBUG_LOG(
              NOX_DEBUG_ERROR, "LEXER",
              "next", "criação do erro falhou\n"
            );
          }

        else if (!NoxError_register(
            p->errors->registry,
            e
          ))
          {
            NOX_DEBUG_LOG(
              NOX_DEBUG_ERROR, "LEXER",
              "next", "criação do registro falhou\n"
            );
          }

        NoxError_free(e);
        /* Advance past the invalid '.' so the lexer does not get stuck. */
        p->pos++;
        p->column++;
        t.type = NOX_TOKEN_INVALID;
        t.literal_type = NOX_TOKEN_LIT_NONE;
        return t;
      }
      else if ((p->source[p->pos] == 'e' ||
                p->source[p->pos] == 'E') && !has_exp) {
        /* Decimal exponent: e/E with optional sign and at least one digit. */
        size_t exp_pos = p->pos + 1;
        size_t exp_col = p->column + 1;
        if (p->source[exp_pos] == '+' || p->source[exp_pos] == '-') {
          exp_pos++;
          exp_col++;
        }
        if (isdigit((unsigned char)p->source[exp_pos])) {
          has_exp = 1;
          t.literal_type = NOX_TOKEN_LIT_FLOAT;
          p->pos = exp_pos;
          p->column = exp_col;
          while (isdigit((unsigned char)p->source[p->pos])) {
            p->pos++;
            p->column++;
          }
          continue;
        }
        break;
      }
      else {
        break;
      };
    }
  }
  // STRING
  else if (c == '"') {
      t.type = NOX_TOKEN_LITERAL;
      t.literal_type = NOX_TOKEN_LIT_STRING;
      p->pos++; // consume "
      p->column++;
      // Token text is the string content: quotes are not part of the lexeme.
      t.start = &p->source[p->pos];
      t.column++;
      while (
        p->source[p->pos] != '"' &&
        p->source[p->pos] != '\0'
      ) {

        /* Line continuation: backslash + newline keeps scanning on next line. */
        if (p->source[p->pos] == '\\' &&
            p->source[p->pos + 1] == '\n') 
          { p->pos += 2; p->column = 1; p->line++;
            while (p->source[p->pos] == ' ' ||
                   p->source[p->pos] == '\t')
              { p->pos++; p->column++; }
            continue; }

        if (p->source[p->pos] == '\\' &&
            p->source[p->pos + 1] == '\r' &&
            p->source[p->pos + 2] == '\n')
          { p->pos += 3; p->column = 1; p->line++;
            while (p->source[p->pos] == ' ' ||
                   p->source[p->pos] == '\t')
              { p->pos++; p->column++; }
            continue; }

        if (p->source[p->pos] == '\n')
          { break; }

        if (p->source[p->pos] == '\\' &&
            p->source[p->pos + 1] != '\0') {
          /* Consume escape sequence so \" does not terminate the string. */
          p->pos++;
          p->column++;
          if (p->source[p->pos] != '\0') {
            p->pos++;
            p->column++;
          }
          continue;
        }

        p->pos++; p->column++; 
      }

      if (p->source[p->pos] == '\0' ||
          p->source[p->pos] == '\n') {
        t.length = &p->source[p->pos] - t.start;
        char msg[64];
        snprintf(msg, sizeof(msg),
          "unterminated string"
        );

        NoxObject_error* e =
          NoxError_create(
            p->filename,
            NOX_ERROR_LEXER,
            NOX_ERROR,
            msg,
            t.line,
            /* Use current lexer position; column advanced across line continuations. */
            p->column,
            p->column + 1,
            NULL
        );

        if (e == NULL)
          {
            NOX_DEBUG_LOG(
              NOX_DEBUG_ERROR, "LEXER",
              "next", "criação do erro falhou\n"
            );
          }

        else if (!NoxError_register(
            p->errors->registry,
            e
          ))
          {
            NOX_DEBUG_LOG(
              NOX_DEBUG_ERROR, "LEXER",
              "next", "criação do registro falhou\n"
            );
          }

        NoxError_free(e);
        t.type = NOX_TOKEN_INVALID;
        t.literal_type = NOX_TOKEN_LIT_NONE;
        return t;
      }
      else {p->pos++; p->column++;} // consume last "
      t.length = &p->source[p->pos - 1] - t.start;
      return t;
  }
  else if (isalpha((unsigned char)c) || c == '_') {
    /* Cast to unsigned char to avoid UB for negative char values. */
    while (isalnum((unsigned char)p->source[p->pos]) || c == '_')
      { p->pos++; p->column++; c = p->source[p->pos]; }
    t.length = &p->source[p->pos] - t.start;

    if (
      t.length == 4 &&
      strncmp(t.start, "null", (int)t.length) == 0
    ) {
      t.type = NOX_TOKEN_LITERAL;
      t.literal_type = NOX_TOKEN_LIT_NULL;
    }

    else if (
      t.length == 4 &&
      strncmp(t.start, "true", (int)t.length) == 0
    ) {
      t.type = NOX_TOKEN_LITERAL;
      t.literal_type = NOX_TOKEN_LIT_TRUE;
    }

    else if (
      t.length == 5 &&
      strncmp(t.start, "false", (int)t.length) == 0
    ) {
      t.type = NOX_TOKEN_LITERAL;
      t.literal_type = NOX_TOKEN_LIT_FALSE;
    }

    // MODIFIERS
    else if (
      t.length == 5 &&
      strncmp(t.start, "const", (int)t.length) == 0
    ) {
      t.type = NOX_TOKEN_CONST_MOD;
    }

    // KEYWORDS
    else if (
      t.length == 4 &&
      strncmp(t.start, "decl", (int)t.length) == 0
    ) {
      t.type = NOX_TOKEN_DECL;
    }
    else if (
      t.length == 2 &&
      strncmp(t.start, "if", (int)t.length) == 0
    ) {
      t.type = NOX_TOKEN_IF;
    }
    else if (
      t.length == 4 &&
      strncmp(t.start, "else", (int)t.length) == 0
    ) {
      t.type = NOX_TOKEN_ELSE;
    }
    else if (
      t.length == 5 &&
      strncmp(t.start, "while", (int)t.length) == 0
    ) {
      t.type = NOX_TOKEN_WHILE;
    }
    else if (
      t.length == 3 &&
      strncmp(t.start, "for", (int)t.length) == 0
    ) {
      t.type = NOX_TOKEN_FOR;
    }
    else if (
      t.length == 6 &&
      strncmp(t.start, "return", (int)t.length) == 0
    ) {
      t.type = NOX_TOKEN_RETURN;
    }

    else if (
      t.length == 3 &&
      strncmp(t.start, "and", (int)t.length) == 0
    ) {
      t.type = NOX_TOKEN_AND;
    }
    else if (
      t.length == 3 &&
      strncmp(t.start, "not", (int)t.length) == 0
    ) {
      t.type = NOX_TOKEN_NOT;
    }
    else if (
      t.length == 2 &&
      strncmp(t.start, "or", (int)t.length) == 0
    ) {
      t.type = NOX_TOKEN_OR;
    }
    else if (
      t.length == 5 &&
      strncmp(t.start, "break", (int)t.length) == 0
    ) { t.type = NOX_TOKEN_BREAK; }
    else if (
      t.length == 8 &&
      strncmp(t.start, "continue", 8) == 0
    ) { t.type = NOX_TOKEN_CONTINUE; }
    else {
      t.type = NOX_TOKEN_IDENTIFIER;
    }

    return t;
  }


  else if (c == '\0') {
    t.type = NOX_TOKEN_EOF;
    return t;
  }
  else {

    char msg[64];
    snprintf(msg, sizeof(msg),
      "invalid token \"%.*s\"",
      (int)t.length,
      t.start
    );

    NoxObject_error* e =
      NoxError_create(
        p->filename,
        NOX_ERROR_LEXER,
        NOX_ERROR,
        msg,
        t.line,
        t.column,
        t.column + t.length,
        NULL
    );

    if (e == NULL)
    {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR, "LEXER",
        "next", "criação do erro falhou\n"
      );
    }

    else if (!NoxError_register(
        p->errors->registry,
        e
      ))
      {
        NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR, "LEXER",
          "next", "criação do registro falhou\n"
        );
      }

    p->pos++;
    p->column++;

    NoxError_free(e);

    return t;
  }

  t.length = &p->source[p->pos] - t.start;

  return t;
}