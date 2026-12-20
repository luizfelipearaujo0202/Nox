#pragma once

// globals.h

#include "../structures/structures.h"

/*
====================
== INITIAL VALUES ==
====================
*/

/* ---------- COLORS ---------- */
#define NOX_COLOR_RESET     "\033[0m"

#define NOX_COLOR_FATAL     "\033[1;38;2;180;0;0m" // BOLD INTENSE DARK RED
#define NOX_COLOR_ERROR     "\033[1;38;2;255;0;0m" // BOLD INTENSE RED
#define NOX_COLOR_NOTE      "\033[1;38;2;255;105;255m" // BOLD LIGHT PURPLE
#define NOX_COLOR_WARNING   "\033[1;38;2;255;135;0m" // BOLD INTENSE ORANGE

#define NOX_COLOR_FILE      "\033[1;38;2;0;255;255m" // BOLD INTENSE CYAN
#define NOX_COLOR_DIGITS    "\033[1;38;2;255;255;255m" // BOLD INTENSE WHITE

#define NOX_COLOR_DEBUG_DEBUG     "\033[1;38;2;130;145;165m" // BOLD BLUE GREY

#define NOX_COLOR_DEBUG_MODULE    "\033[1;38;2;100;180;255m" // BOLD LIGHT CYAN
#define NOX_COLOR_DEBUG_FUNCTION  "\033[1;38;2;0;170;255m" // BOLD LIGHT BLUE
#define NOX_COLOR_DEBUG_TRACE     "\033[1;38;2;235;110;95m" // BOLD CORAL
#define NOX_COLOR_DEBUG_FATAL     NOX_COLOR_FATAL
#define NOX_COLOR_DEBUG_ERROR     NOX_COLOR_ERROR
#define NOX_COLOR_DEBUG_WARNING   NOX_COLOR_WARNING
#define NOX_COLOR_DEBUG_VERIFY    "\033[1;38;2;180;100;255m" // BOLD LIGHT PURPLE
#define NOX_COLOR_DEBUG_INFO      "\033[1;38;2;0;200;150m" // BOLD LIGHT AQUA GREEN
#define NOX_COLOR_DEBUG_MEMORY    "\033[1;38;2;220;190;80m" // BOLD GOLD
#define NOX_COLOR_DEBUG_DRAW      "\033[1;38;2;170;170;170m" // BOLD GREY
/* ---------------------------- */

static inline void
  NoxMem_free(
    void* ptr,
    const char* caller,
    int reg
  );

static inline void*
  NoxMem_alloc(
    size_t size,
    const char* caller,
    int reg
  );

static inline void*
  NoxMem_realloc(
    void* ptr,
    size_t size,
    const char* caller,
    int reg
  );

#ifndef NOX_DYNAMIC_ARRAY_ENABLED
#  define NOX_DYNAMIC_ARRAY_ENABLED 0
#endif

#ifndef NOX_MEM_LOGGER_INTERNAL
#  define NOX_MEM_LOGGER_INTERNAL 0
#endif

extern unsigned int NOX_DEBUG_ENABLED;
extern unsigned int NOX_DEBUG;
extern unsigned int NOX_DIAGNOSTIC_MODE;

static int NOX_MEM_INIT_FAILED = 0;

// ====================


/*
=====================================
== MEM_LOGGER (mem_logger.h) FLAGS ==
=====================================
*/

// INITIALIZER & DESTROYER
/*
 * Armadilha de inicialização: se NoxMem_init falha, o contexto ainda está
 * NULL e desreferenciá-lo aqui derruba o processo antes de qualquer erro
 * de alocação ser tratado. Só a flag de falha é escrita; o ponteiro intocado.
 */
#define NOX_MEM_INIT() \
  do { \
    if (!NoxMem_init()) { \
      NOX_MEM_INIT_FAILED = 1; \
      break; \
    } \
    NOX_MEM_INIT_FAILED = 0; \
    NOX_MEM_CTX->initialized = 1; \
  } while (0)

#define NOX_MEM_DESTROY() \
  do { \
    if (!NOX_MEM_CTX->initialized) { \
      break; \
    } \
    NoxMem_destroy(); \
    break; \
  } while (0)

#define NOX_MEM_FREE(ptr) \
  NoxMem_free(ptr, __func__, 1)

#define NOX_MEM_ALLOC(size) \
  NoxMem_alloc(size, __func__, 1)

#define NOX_MEM_REALLOC(ptr, size) \
  NoxMem_realloc(ptr, size, __func__, 1)


#define NOX_MEM_FREE_NOREGISTRY(ptr) \
  NoxMem_free(ptr, __func__, 0)
#define NOX_MEM_ALLOC_NOREGISTRY(size) \
  NoxMem_alloc(size, __func__, 0)

#define NOX_MEM_REALLOC_NOREGISTRY(ptr, size) \
  NoxMem_realloc(ptr, size, __func__, 0)

// ==================================



/*
===========================================
== DYNAMIC ARRAY (dynamic_array.h) FLAGS ==
===========================================
*/

#if NOX_DYNAMIC_ARRAY_ENABLED
#  if NOX_MEM_LOGGER_INTERNAL
#    define NOX_MEM_DYNA_ALLOC(size) \
      NOX_MEM_ALLOC_NOREGISTRY(size)
#    define NOX_MEM_DYNA_REALLOC(ptr, size) \
      NOX_MEM_REALLOC_NOREGISTRY(ptr, size)
#    define NOX_MEM_DYNA_FREE(ptr) \
      NOX_MEM_FREE_NOREGISTRY(ptr)
#  else
#    define NOX_MEM_DYNA_ALLOC(size) \
      NOX_MEM_ALLOC(size)
#    define NOX_MEM_DYNA_REALLOC(ptr, size) \
      NOX_MEM_REALLOC(ptr, size)
#    define NOX_MEM_DYNA_FREE(ptr) \
      NOX_MEM_FREE(ptr)
#  endif
#else
#    define NOX_MEM_DYNA_ALLOC(size) \
      NOX_MEM_ALLOC_NOREGISTRY(size)
#    define NOX_MEM_DYNA_REALLOC(ptr, size) \
      NOX_MEM_REALLOC_NOREGISTRY(ptr, size)
#    define NOX_MEM_DYNA_FREE(ptr) \
      NOX_MEM_FREE_NOREGISTRY(ptr)
#  endif

// ========================================




/*
============================
== DEBUG FLAGS AND MACROS ==
============================
*/
/*
'NOX_DEBUG' é um switch mestre escrito pelo main
depois de ler os argumentos. Qualquer '-debug=...' diferente de
'none' liga; sem flag ou '-debug=none' mantém o caminho rápido.
As categorias em NOX_DEBUG_ENABLED continuam filtrando as linhas.
*/
// Master switch: main sets NOX_DEBUG from argv, so logging stays opt-in at runtime.
#define NOX_DEBUG_COND(level) (NOX_DEBUG && (NOX_DEBUG_ENABLED & (level)))

typedef enum {
  NOX_DEBUG_NONE = 0,
  NOX_DEBUG_TRACE = 1 << 0,  // 0000001
  NOX_DEBUG_VERIFY = 1 << 1, // 0000010
  NOX_DEBUG_INFO = 1 << 2,   // 0000100
  NOX_DEBUG_ERROR = 1 << 3,  // 0001000
  NOX_DEBUG_FATAL = 1 << 4,  // 0010000
  NOX_DEBUG_MEMORY = 1 << 5, // 0100000
  NOX_DEBUG_DRAW = 1 << 6,   // 1000000
  NOX_DEBUG_ALL = 0xFFFF     // todos os bits
} Nox_DebugLevel;

#define NOX_DEBUG_LOG(level, module, function, ...) \
  do { \
      if (NOX_DEBUG_COND(level)) { \
        const char* color_str = \
          ((level) & NOX_DEBUG_TRACE)  ? NOX_COLOR_DEBUG_TRACE  : \
          ((level) & NOX_DEBUG_VERIFY) ? NOX_COLOR_DEBUG_VERIFY : \
          ((level) & NOX_DEBUG_INFO)   ? NOX_COLOR_DEBUG_INFO   : \
          ((level) & NOX_DEBUG_FATAL)  ? NOX_COLOR_DEBUG_FATAL  : \
          ((level) & NOX_DEBUG_ERROR)  ? NOX_COLOR_DEBUG_ERROR  : \
          ((level) & NOX_DEBUG_MEMORY) ? NOX_COLOR_DEBUG_MEMORY : \
          ((level) & NOX_DEBUG_DRAW)   ? NOX_COLOR_DEBUG_DRAW   : \
          ""; \
        \
\
        const char *lvl_str = \
          ((level) & NOX_DEBUG_TRACE)  ? "trace"  : \
          ((level) & NOX_DEBUG_VERIFY) ? "verify" : \
          ((level) & NOX_DEBUG_INFO)   ? "info"   : \
          ((level) & NOX_DEBUG_FATAL)  ? "fatal"  : \
          ((level) & NOX_DEBUG_ERROR)  ? "error"  : \
          ((level) & NOX_DEBUG_MEMORY) ? "mem"    : \
          ((level) & NOX_DEBUG_DRAW) ? "draw" \
          : "unknown"; \
\
        if ((function != NULL) && (function)[0]) \
          printf("%s[%s%s%s%s - %s%s%s %s(%s)]%s ", \
            color_str, NOX_COLOR_RESET, \
            NOX_COLOR_DEBUG_MODULE, (module), NOX_COLOR_RESET, \
            NOX_COLOR_DEBUG_FUNCTION, (function), NOX_COLOR_RESET, \
            color_str, lvl_str, NOX_COLOR_RESET \
          ); \
\
        else if ((module) && (module)[0]) \
          printf("%s[%s%s%s%s %s(%s)]%s ", \
            color_str, NOX_COLOR_RESET, \
            NOX_COLOR_DEBUG_MODULE, (module), NOX_COLOR_RESET, \
            color_str, lvl_str, NOX_COLOR_RESET   \
          ); \
\
        printf(__VA_ARGS__); \
      } \
  } while (0)        

#define NOX_DEBUG_TREE(branch, ...) \
  do { \
      if (NOX_DEBUG) \
          printf("%s[DEBUG -%s %s%s%s%s]%s " branch "\n", \
            NOX_COLOR_DEBUG_DEBUG, NOX_COLOR_RESET, \
            NOX_COLOR_DEBUG_FUNCTION, __func__, NOX_COLOR_RESET, \
            NOX_COLOR_DEBUG_DEBUG, NOX_COLOR_RESET, \
            ##__VA_ARGS__\
          ); \
  } while (0)
// ============================


/*
=================
==== HELPERS ====
=================
*/

static inline const char*
  NoxAux_unescape_continuation
  (NoxObject_token* t) {
  char* out = (char*)
    NOX_MEM_ALLOC(t->length + 1);
  
  if (out == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "AUXILIAR",
      __func__,
      "failed to allocate 'out'\n"
    );
    return NULL;
  }

  int j = 0;
  for (size_t i = 0; i < t->length; i++) {
    if (
      i + 1 < t->length &&
      t->start[i] == '\\' &&
      t->start[i + 1] == '\n'
    ) {
      i++;
      while (
        i + 1 < t->length &&
        (t->start[i + 1] == ' ' || t->start[i + 1] == '\t')
      ) { i++; }
    }

    else if (
      i + 2 < t->length &&
      t->start[i] == '\\' &&
      t->start[i + 1] == '\r' &&
      t->start[i + 2] == '\n'
    ) {
      i += 2;
      while (
        i + 1 < t->length &&
        (t->start[i + 1] == ' ' || t->start[i + 1] == '\t')
      ) { i++; }
    }

    else if (
      i + 1 < t->length &&
      t->start[i] == '\\'
    ) {
      char esc = t->start[i + 1];
      if (esc == 'n') { out[j++] = '\n'; }
      else if (esc == 'r') { out[j++] = '\r'; }
      else if (esc == 't') { out[j++] = '\t'; }
      else { out[j++] = esc; }
      i++;
    }

    else {
      out[j++] = t->start[i];
    }
  }

  out[j] = '\0';

  return out;
}

/* ================= */
