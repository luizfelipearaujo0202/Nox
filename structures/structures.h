#pragma once

#include <stddef.h>
#include <stdio.h>
#include <string.h>
// structures.h

typedef enum {
NOX_BOOL_FALSE,
NOX_BOOL_TRUE
} Nox_BooleanType;

// ==== DYNAMIC ARRAY ====

// Destructor, destroy a single element
typedef void (NoxObject_dynamic_array_destructor)(void* element);

// Copy, used by dynamic array to copy a @src to @dest
typedef Nox_BooleanType
  (NoxObject_dynamic_array_copy)(void* dest, const void* src);

// Compare, used by search of dynamic array
typedef Nox_BooleanType
  (NoxObject_dynamic_array_compare)
  (const void* element, const void* criteria);


  typedef
struct NoxObject_dynamic_array {
  void* data;
  size_t count;
  size_t capacity;
  size_t element_size;
  NoxObject_dynamic_array_destructor* destructor;
  NoxObject_dynamic_array_copy* copier;
  NoxObject_dynamic_array_compare* comparator;
} NoxObject_dynamic_array;

// =======================

// ==== MEMORY LOGGER ====

  typedef
struct {
  NoxObject_dynamic_array* data;
  int initialized;
} NoxObject_memory_context;

  typedef 
struct {
  int freed;
  void* ptr;
  int size;
  const char* caller;
  const char* func;
} NoxObject_memory_record;

// =======================

// ==== LEXER ====

typedef enum
{
NOX_TOKEN_NEW_LINE, // '\n'
NOX_TOKEN_SEMICOLON, // ';'

NOX_TOKEN_IDENTIFIER, // variável
NOX_TOKEN_LITERAL, // valor literal

NOX_TOKEN_INCREMENT, // '++'
NOX_TOKEN_DECREMENT, // '--'

NOX_TOKEN_PLUS, // '+'
NOX_TOKEN_MINUS, // '-'
NOX_TOKEN_STAR, // '*'
NOX_TOKEN_SLASH, // '/'
NOX_TOKEN_PERCENT, // '%'

NOX_TOKEN_EQUAL, // '=='
NOX_TOKEN_NOT_EQUAL, // '!='
NOX_TOKEN_LESS, // '<'
NOX_TOKEN_GREATER, // '>'
NOX_TOKEN_LESS_EQUAL, // '<='
NOX_TOKEN_GREATER_EQUAL, // '>='

NOX_TOKEN_ASSIGN, // '='
NOX_TOKEN_PLUS_ASSIGN, // '+='
NOX_TOKEN_MINUS_ASSIGN, // '-='
NOX_TOKEN_STAR_ASSIGN, // '*='
NOX_TOKEN_SLASH_ASSIGN, // '/='
NOX_TOKEN_PERCENT_ASSIGN, // '%='

NOX_TOKEN_LPAREN, // '('
NOX_TOKEN_RPAREN, // ')'
NOX_TOKEN_LBRACE, // '{'
NOX_TOKEN_RBRACE, // '}'
NOX_TOKEN_PIPE,   // '|'

NOX_TOKEN_DECL,   // 'decl' to declare something without initial value/implementation
NOX_TOKEN_IF,
NOX_TOKEN_ELSE, 
NOX_TOKEN_FOR,
NOX_TOKEN_WHILE,
NOX_TOKEN_RETURN,

NOX_TOKEN_CONST_MOD, // const modifier

NOX_TOKEN_AND,
NOX_TOKEN_OR,
NOX_TOKEN_NOT,

NOX_TOKEN_BREAK,
NOX_TOKEN_CONTINUE,

NOX_TOKEN_INVALID,
NOX_TOKEN_EOF,
} 
Nox_TokenType;

typedef enum {
NOX_TOKEN_LIT_NONE,
NOX_TOKEN_LIT_INT,
NOX_TOKEN_LIT_FLOAT,
NOX_TOKEN_LIT_STRING,
NOX_TOKEN_LIT_TRUE,
NOX_TOKEN_LIT_FALSE,
NOX_TOKEN_LIT_NULL
} Nox_TokenLiteralType;

typedef struct {
  Nox_TokenType type;
  Nox_TokenLiteralType literal_type;
  const char* start;

  size_t line;
  size_t column;

  size_t length;
} NoxObject_token;

// ===============