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
NOX_NEW_LINE, // '\n'
NOX_SEMICOLON, // ';'

NOX_IDENTIFIER, // variável
NOX_LITERAL, // valor literal

NOX_INCREMENT, // '++'
NOX_DECREMENT, // '--'

NOX_PLUS, // '+'
NOX_MINUS, // '-'
NOX_STAR, // '*'
NOX_SLASH, // '/'
NOX_PERCENT, // '%'

NOX_EQUAL, // '=='
NOX_NOT_EQUAL, // '!='
NOX_LESS, // '<'
NOX_GREATER, // '>'
NOX_LESS_EQUAL, // '<='
NOX_GREATER_EQUAL, // '>='

NOX_ASSIGN, // '='
NOX_PLUS_ASSIGN, // '+='
NOX_MINUS_ASSIGN, // '-='
NOX_STAR_ASSIGN, // '*='
NOX_SLASH_ASSIGN, // '/='
NOX_PERCENT_ASSIGN, // '%='

NOX_LPAREN, // '('
NOX_RPAREN, // ')'
NOX_LBRACE, // '{'
NOX_RBRACE, // '}'
NOX_PIPE,   // '|'

NOX_DECL,   // 'decl' to declare something without initial value/implementation
NOX_IF,
NOX_ELSE, 
NOX_WHILE,
NOX_FOR,
NOX_RETURN,

NOX_CONST_MOD, // const modifier

NOX_AND,
NOX_OR,
NOX_NOT,

NOX_BREAK,
NOX_CONTINUE,

NOX_INVALID_TOKEN,
NOX_EOF_TOKEN,
} 
Nox_TokenType;

typedef enum {
NOX_VALUE_NONE,
NOX_VALUE_INT_LITERAL,
NOX_VALUE_FLOAT_LITERAL,
NOX_VALUE_STRING_LITERAL,
NOX_VALUE_TRUE,
NOX_VALUE_FALSE,
NOX_VALUE_NULL_LITERAL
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