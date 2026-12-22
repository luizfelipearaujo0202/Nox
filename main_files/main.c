#define _GNU_SOURCE // permitir strtok_r
// main.c


#include <string.h>
#include <stdio.h>

#include "../aux_files/mem_logger.h"

#include "../error/error_structures.h"
#include "../error/error_registry.h"
#include "error.h"

#include "../var/var_table.h"
#include "../var/var_scope.h"

#include "../structures/exec_structures.h"
#include "../structures/ast_structures.h"
#include "../structures/structures.h"

#include "../aux_files/token_array.h"
#include "../aux_files/dynamic_array.h"

#include "../aux_files/file_ctrl.h"

#include "../aux_files/debug.h"

#include "lexer.h"
#include "parser.h"
#include "semantic_analyzer.h"
#include "bc_compiler.h"

#include "executor.h"

unsigned int NOX_DEBUG_ENABLED = 0;
// Master switch decided by main: -debug=... != none turns logging on.
unsigned int NOX_DEBUG = 0;
unsigned int NOX_DIAGNOSTIC_MODE = 0;

#include "../aux_files/globals.h"

// Helper to show errors
int NoxMain_show_errors(
  const char* source,
  NoxObject_error_registry* arr
) {
  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "MAIN",
    "",
    "Iniciando loop para logs de erros\n"
  );
  while (arr->data->count > 0) {
    NOX_DEBUG_LOG(NOX_DEBUG_INFO,
      "MAIN",
      "",
      "======= count = %zu =======\n",
      arr->data->count
    );

    NOX_DEBUG_LOG(NOX_DEBUG_INFO,
      "MAIN",
      "",
      "Coletando registro de erro\n"
    );
    NoxObject_error_registration* e =
        NoxError_get_first(arr);
    if (e == NULL || e->error == NULL) 
      { NOX_DEBUG_LOG(NOX_DEBUG_INFO,
          "MAIN",
          "",
          "erro nulo: finalizando loop\n"
        );
        return 1; }

    NoxError_render_line(e->error, source);

    if (!NoxError_regarray_remove(arr, e)) {
      NOX_DEBUG_LOG(NOX_DEBUG_INFO,
        "MAIN",
        "",
        "não pôde remover registro\n"
      );
      return 1;
    }
  }

  return 0;
}

/* Limpeza central: evita esquecer NOX_MEM_DESTROY() nos retornos iniciais. */
static inline int NoxMain_cleanup_and_exit(int code) {
  NoxBCCompiler_context_destroy();
  NOX_MEM_DESTROY();
  return code;
}

int main(int argc, char* argv[]) {
  if (argc < 2) {
    /* Guard argv[0] in case the runtime provides argc < 1. */
    printf("Uso: %s <arquivo.nox>\n", (argc >= 1 && argv[0] != NULL) ? argv[0] : "nox");
    return 1;
  }

  /*
  Iniciando o contexto do registro de memória
  A função atribui valores à um contexto onde cada
  malloc, free e realloc é guardado se possível
  */
  NOX_MEM_INIT();

  char* filename = NULL;
  if (argc >= 2) {
    for (int i = 1; i < argc; i++) {
      if (strcmp(argv[i], "--diag") == 0) {
        NOX_DIAGNOSTIC_MODE = 1;
        printf(NOX_COLOR_WARNING "WARNING: diagnostic mode (--diag) may produce cascading errors caused by parser error recovery\n\n" NOX_COLOR_RESET);
      }
      else if (strncmp(argv[i], "-debug=", 7) == 0)
      {
        char* saveptr = NULL;
        char* token = strtok_r(argv[i] + 7, ",", &saveptr);
        while (token != NULL) {
          if (strcmp(token, "all") == 0)
            { NOX_DEBUG_ENABLED |= NOX_DEBUG_ALL; }
          else if (strcmp(token, "trace") == 0)
            { NOX_DEBUG_ENABLED |= NOX_DEBUG_TRACE; }
          else if (strcmp(token, "verify") == 0)
            { NOX_DEBUG_ENABLED |= NOX_DEBUG_VERIFY; }
          else if (strcmp(token, "info") == 0)
            { NOX_DEBUG_ENABLED |= NOX_DEBUG_INFO; }
          else if (strcmp(token, "memory") == 0)
            { NOX_DEBUG_ENABLED |= NOX_DEBUG_MEMORY; }
          else if (strcmp(token, "error") == 0)
            { NOX_DEBUG_ENABLED |= NOX_DEBUG_ERROR; }
          else if (strcmp(token, "fatal") == 0)
            { NOX_DEBUG_ENABLED |= NOX_DEBUG_FATAL; }
          else if (strcmp(token, "draw") == 0)
            { NOX_DEBUG_ENABLED |= NOX_DEBUG_DRAW; }
          else if (strcmp(token, "none") == 0)
            { NOX_DEBUG_ENABLED = NOX_DEBUG_NONE; }

          else if (strcmp(token, "help") == 0)
          {
            printf("Available commands to 'debug':\n");
            printf("  1. all: show all\n");
            printf("  2. none: silent debug\n");
            printf("  3. trace: show only 'trace' messages\n");
            printf("  4. verify: show only 'verify' messages\n");
            printf("  5. info: show only 'info' messages\n");
            printf("  6. memory: show only 'mem' messages\n");
            printf("  7. error: show only 'error' messages\n");
            printf("  8. fatal: show only fatal error messages\n");
            printf("  9. draw: show only drawings\n");
            printf("Can be combined like '-debug=info,verify'\n");
            return NoxMain_cleanup_and_exit(1);
          }
          else {
            printf("'-debug=': invalid flag; type -debug=help to get available commands\n");
            
            return NoxMain_cleanup_and_exit(1);
          }

          token = strtok_r(NULL, ",", &saveptr);
        }

        // 'none' is the only token that leaves the master switch off.
        NOX_DEBUG = (NOX_DEBUG_ENABLED != NOX_DEBUG_NONE) ? 1 : 0;
      }
      else {
        filename = argv[i];
      }
    }
  }

  if (filename == NULL) {
    fprintf(stderr, "error: file not specified\n");
    
    return NoxMain_cleanup_and_exit(1);
  }

  char* src = NoxFile_read(filename);

  if (src == NULL) {
    fprintf(stderr, "error: error while reading file\n");
    return NoxMain_cleanup_and_exit(1);
  }

  NoxObject_error_context context = {filename,NoxError_create_regarray()};

  if (context.registry == NULL)
    { NOX_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "MAIN",
        "",
        "error: failed to allocate the error record array\n"
      );
      NOX_MEM_FREE(src);
      
      return NoxMain_cleanup_and_exit(1); }

  NoxObject_lexer_position lexer = {
    filename,
      src,
      1, 1,
      0,
      &context,
      .diagnostic = (NOX_DIAGNOSTIC_MODE)
      ? NOX_BOOL_TRUE
      : NOX_BOOL_FALSE
  };

  NoxObject_token_array arr = {0};

  for (;;) {
    NoxObject_token t = NoxLexer_next(&lexer);

    if (t.type == NOX_INVALID_TOKEN) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "MAIN",
        "",
        "error: detected invalid token from lexer\n"
      );
      /* Ensure parser can see an EOF even when lexer reports an allocation/error token. */
      if ((arr.count == 0 || arr.data[arr.count - 1].type != NOX_EOF_TOKEN) &&
          !NOX_DIAGNOSTIC_MODE) {
        NoxObject_token eof_t = {0};
        eof_t.type = NOX_EOF_TOKEN;
        eof_t.line = lexer.line;
        eof_t.column = lexer.column;
        eof_t.start = &lexer.source[lexer.pos];
        eof_t.length = 0;
        (void)NoxToken_array_push(&arr, eof_t);
      }

      if (!NOX_DIAGNOSTIC_MODE)
        { break; }
    }

    if (!NoxToken_array_push(&arr, t) && !NOX_DIAGNOSTIC_MODE) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "MAIN",
        "",
        "error: cannot push token\n"
      );
      /* Record a fatal error so callers do not exit silently without diagnostics. */
      NoxObject_error* push_err = NoxError_create(
        filename,
        NOX_ERROR_RUNTIME, NOX_ERROR,
        "failed to push token into token array",
        t.line, t.column, t.column + t.length, NULL
      );
      if (push_err != NULL) {
        (void)NoxError_register(context.registry, push_err);
        NoxError_free(push_err);
      }
      if (arr.count == 0 || arr.data[arr.count - 1].type != NOX_EOF_TOKEN) {
        NoxObject_token eof_t = {0};
        eof_t.type = NOX_EOF_TOKEN;
        eof_t.line = t.line;
        eof_t.column = t.column;
        eof_t.start = t.start;
        eof_t.length = 0;
        (void)NoxToken_array_push(&arr, eof_t);
      }
      break;
    }

    if (t.type == NOX_EOF_TOKEN) 
      { break; }
  }

  if (context.registry->data->count > 0) {
    NoxMain_show_errors(src, context.registry);

    if (!NOX_DIAGNOSTIC_MODE) {
      NoxError_regarray_free(context.registry);
      NoxToken_array_free(&arr);
      NOX_MEM_FREE(src);
      return NoxMain_cleanup_and_exit(1); 
    }
  }

  NoxObject_parser_info parser = {
    .loop_depth = 0,
    .tokens = arr.data,
    .count = arr.count,
    .pos = 0,
    .errors = &context,
    .diagnostic = (NOX_DIAGNOSTIC_MODE)
      ? NOX_BOOL_TRUE
      : NOX_BOOL_FALSE
  };

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "MAIN",
    "",
    "Total de tokens: %zu\n\n", arr.count
  );

  for (size_t i = 0; i < arr.count; i++) {
    char token[128];
    /* Clamp length to avoid negative/oversized %.*s width from size_t->int conversion. */
    int tlen = (arr.data[i].length > (size_t)(sizeof(token) - 1))
      ? (int)(sizeof(token) - 1)
      : (int)arr.data[i].length;
    if (tlen < 0) { tlen = 0; }
    snprintf(
      token, sizeof(token),
      "%.*s",
      tlen, 
      arr.data[i].start
    );
    NOX_DEBUG_LOG(NOX_DEBUG_INFO,
      "MAIN",
      "",
      "Token: %s | Texto: '%s' | Tamanho: %zu\n",
      NoxDebug_show_token(&arr.data[i]),
      (token[0] == '\n' ? "\\n" : token),
      arr.data[i].length
    );
  }

  NoxObject_AST_program* pb = NoxParser_parse_program(&parser);
  if (pb == NULL)
    { NOX_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "MAIN",
        "",
        "'pb' = null\n"
      );
      
      NoxMain_show_errors(src, context.registry);

      NoxError_regarray_free(context.registry);
      NoxToken_array_free(&arr);
      NOX_MEM_FREE(src);
      
      return NoxMain_cleanup_and_exit(1);
    }


  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "MAIN", "",
    "inicializando contexto do analisador semântico\n"
  );

  if (!NoxSemantic_context_init(
    context.filename, context.registry
  )) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "MAIN", "",
      "falha na criação do contexto do analisador semântico\n"
    );

    NoxError_regarray_free(context.registry);

    NoxFile_free(src);
    NoxParser_program_free(pb);

    NoxToken_array_free(&arr);
    
    return NoxMain_cleanup_and_exit(1);
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "MAIN", "",
    "iniciando analisador semântico\n"
  );
  NoxObject_semantic_result sema_res =
    NoxSemantic_analyze(pb);

  NOX_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "MAIN", "",
    "fatal = %s | resultado = %s\n",
    sema_res.had_fatal ? "true" : "false",
    sema_res.result ? "true" : "false"
  );

  if (sema_res.had_fatal) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "MAIN", "",
      "fatal detectado\n"
    );

    NoxSemantic_context_destroy();

    NoxError_regarray_free(context.registry);

    NoxFile_free(src);
    NoxParser_program_free(pb);

    NoxToken_array_free(&arr);
    
    return NoxMain_cleanup_and_exit(1);
  }
  /*
  Erro semântico "suave" (resultado falso): no modo normal
  para aqui. Em --diag segue pro executor e o erro fica no
  registry pra ser impresso no final junto com os demais.
  */
  if (!sema_res.result && !NOX_DIAGNOSTIC_MODE) {
    NoxMain_show_errors(src, context.registry);

    NoxSemantic_context_destroy();

    NoxError_regarray_free(context.registry);

    NoxFile_free(src);
    NoxParser_program_free(pb);

    NoxToken_array_free(&arr);

    return NoxMain_cleanup_and_exit(1);
  }

  /* O executor não usa o contexto do analisador. */
  NoxSemantic_context_destroy();

  /* Inicialização do contexto do compilador */
  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "MAIN",
    "",
    "Iniciando contexto do compilador\n"
  );
  NoxBCCompiler_context_init();

  NoxObject_AST_node* node = *(NoxObject_AST_node**)NoxDynaArr_get(pb->statements, 0);

  NOX_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "MAIN", "",
    "node type = %s\n",
    NoxDebug_show_ast_type(node)
  );

  if (!NoxBCCompiler_compile_literal(node))
  {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "MAIN",
      "",
      "falha na compilação de literal\n"
    );
  }

  NoxDebug_show_bytecode(NOX_BC_CTX);

  NoxError_regarray_free(context.registry);

  NoxParser_program_free(pb);
  NoxFile_free(src);

  NoxToken_array_free(&arr);

  return NoxMain_cleanup_and_exit(1);

  // Execution context mounting
  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "MAIN",
    "",
    "Criando HashTable global (index 0)\n"
  );
  // Mounting execution items

  /*
  Uma única chave de 128 bits para a VM inteira,
  gerada ANTES de qualquer tabela: assim a tabela
  global e as tabelas de escopo embaralham nomes
  exatamente da mesma forma.
  */
  uint8_t unique_hashtable_key[16];
  NoxHashTable_gen_seed(
    unique_hashtable_key, &context
  );

  NoxObject_hash_table* hashtable =
      NoxHashTable_create(
        4, 3, 10, unique_hashtable_key
      );
  if (hashtable == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "MAIN",
      "",
      "HashTable não pôde ser alocada\n"
    );

    NoxError_regarray_free(context.registry);

    NoxParser_program_free(pb);
    NoxFile_free(src);

    NoxToken_array_free(&arr);

    return NoxMain_cleanup_and_exit(1);
  }

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "MAIN",
    "",
    "Criando array de HashTables\n"
  );

  NoxObject_dynamic_array* scope_stack =
    NoxScopeStack_create();

  if (scope_stack == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "MAIN",
      "",
      "Escopo não pôde ser alocado\n"
    );

    NoxFile_free(src);

    NoxParser_program_free(pb);
    NoxError_regarray_free(context.registry);

    NoxToken_array_free(&arr);

    NoxHashTable_free(hashtable);
    return NoxMain_cleanup_and_exit(1);
  }

  /*
  Pool de tabelas vazias. O destructor libera as
  tabelas que sobrarem no cleanup final; as que
  forem reaproveitadas saem via detach (sem free).
  */
  NoxObject_dynamic_array* scope_pool =
    NoxDynaArr_create(
      sizeof(NoxObject_hash_table*),
      NULL,
      NoxScopeStack_destructor,
      NULL
    );

  if (scope_pool == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL, "MAIN", "",
      "Pool de escopos não pôde ser alocado\n"
    );

    NoxFile_free(src);

    NoxParser_program_free(pb);
    NoxError_regarray_free(context.registry);

    NoxToken_array_free(&arr);

    NoxHashTable_free(hashtable);
    NoxDynaArr_free(scope_stack);
    return NoxMain_cleanup_and_exit(1);
  }

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "MAIN",
    "",
    "Montando contexto do Executor\n"
  );
  NoxObject_exec_context exec_context;
  exec_context.program = pb;

  exec_context.index = 0;
  // The executor can be reajusted automatically
  // when 'node' is null
  exec_context.node = NULL;

  exec_context.flow = NOX_FLOW_NONE;

  exec_context.scope = scope_stack;
  exec_context.table = hashtable;

  exec_context.errors = &context;
  exec_context.diagnostic = (NOX_DIAGNOSTIC_MODE)
    ? NOX_BOOL_TRUE
    : NOX_BOOL_FALSE;

  // A mesma chave já gerada antes da tabela global
  memcpy(
    exec_context.unique_hashtable_key,
    unique_hashtable_key, 16
  );

  exec_context.scope_pool = scope_pool;

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "MAIN", "",
    "Adicionando HashTable global na stack\n"
  );
  if (!NoxScopeStack_push(
    &exec_context,
    hashtable
  )) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "MAIN",
      "",
      "HashTable global não pôde ser adicionada na stack\n"
    );

    NoxFile_free(src);

    NoxParser_program_free(pb);
    NoxError_regarray_free(context.registry);

    NoxToken_array_free(&arr);

    NoxHashTable_free(hashtable);
    NoxDynaArr_free(scope_stack);
    NoxDynaArr_free(scope_pool);
    return NoxMain_cleanup_and_exit(1);
  }

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "MAIN",
    "",
    "Executando\n"
  );
  int exec_failed = 0;
  if (!NoxExec_process_all(&exec_context)) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "MAIN",
      "",
      "A execução falhou\n"
    );
    exec_failed = 1;
  }

  int r =
    NoxMain_show_errors(src, exec_context.errors->registry);
  /* Propagate execution failure without inventing success when no error was rendered. */
  if (exec_failed && r == 0) { r = 1; }

  NOX_DEBUG_LOG(NOX_DEBUG_INFO,
    "MAIN",
    "",
    "done.\n"
  );


  NoxFile_free(src);

  NoxParser_program_free(pb);

  NoxToken_array_free(&arr);

  NoxDynaArr_free(scope_stack);
  NoxDynaArr_free(scope_pool);

  NoxError_regarray_free(context.registry);

  // Verifies the heap manually
  NoxMem_verify();
  return NoxMain_cleanup_and_exit(r);
}