#pragma once

#include "../aux_files/mem_logger.h"
#include "../aux_files/dynamic_array.h"

#include "../structures/semantic_structures.h"
#include "../structures/structures.h"

#include "../var/var.h"
#include "../error/error_registry.h"

extern NoxObject_semantic_context* NOX_SEMANTIC_CTX;

/* -------------------------
NoxSemantic_context auxiliar
------------------------- */
static inline Nox_BooleanType
  NoxSemantic_context_is_valid(
    Nox_BooleanType require_global_scope
  ) 
  {
  NOX_SEMANTIC_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "ctx=%s",
    (NOX_SEMANTIC_CTX == NULL) ? "NULL" : "ok"
  );

  if (NOX_SEMANTIC_CTX == NULL) return NOX_BOOL_FALSE;

  NOX_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "", "",
    " | valid scope_stack=%s | valid reg=%s | param=%s",
    NoxDynaArr_is_valid(NOX_SEMANTIC_CTX->scope_stack) ? "true" : "FALSE",
    NoxError_regarray_is_valid(NOX_SEMANTIC_CTX->registry) ? "true" : "FALSE",
    require_global_scope ? "true" : "false"
  );

  if (require_global_scope) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_VERIFY,
      "", "",
      " | global scope=%s",
      NOX_SEMANTIC_CTX->scope_stack->count == 0
      ? "missing" : "ok"
    );
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "", "", "\n"
  );

  if (
    !NoxDynaArr_is_valid(NOX_SEMANTIC_CTX->scope_stack) ||
    !NoxError_regarray_is_valid(NOX_SEMANTIC_CTX->registry) ||
    NOX_SEMANTIC_CTX->filename == NULL
  ) { return NOX_BOOL_FALSE; }

  if (require_global_scope &&
      NOX_SEMANTIC_CTX->scope_stack->count == 0)
    { return NOX_BOOL_FALSE; }

  return NOX_BOOL_TRUE;
}
/* ---------------------- */

/* =====================
Semantic symbols control
===================== */

static inline NoxObject_semantic_symbol*
NoxSemantic_symbol_create(
  NoxObject_token* name_token,
  NoxObject_token* decl_token,
  Nox_ValueType decl_type,
  Nox_BooleanType explicit_type,
  size_t depth
) {
  if (name_token == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "SEMANTIC SYMBOL",
      "create",
      "name_token = NULL\n"
    );

    return NULL;
  }

  NoxObject_semantic_symbol* s =
    (NoxObject_semantic_symbol*)
    NOX_MEM_ALLOC(
      sizeof(NoxObject_semantic_symbol)
    );

  if (s == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "SEMANTIC SYMBOL",
      "create",
      "falha na alocação do novo símbolo\n"
    );

    return NULL;
  }

  s->name_token = name_token;
  s->name_len = name_token->length;
  s->declaration_token = decl_token;

  s->declared_type = decl_type;
  s->explicit_type = explicit_type;

  s->scope_depth = depth;

  return s;
}


// Only releases the structure because
// all the tokens are shared
static inline void
NoxSemantic_symbol_destroy(
  NoxObject_semantic_symbol* s
) { NOX_MEM_FREE(s); }


/* ------------------------
  NoxDynamicArray auxiliars 
------------------------ */
static inline void
NoxSemantic_symbol_destructor
  (void* element)
{
  if (element == NULL) return;
  NoxSemantic_symbol_destroy(
    *(NoxObject_semantic_symbol**)element
  );
}

/*
@element type: NoxObject_semantic_symbol*
@criteria type: NoxObject_token*
*/
static inline Nox_BooleanType
NoxSemantic_symbol_comparator(
  const void* element, const void* criteria
) {
  if (element == NULL || criteria == NULL)
    { return NOX_BOOL_FALSE; }

  NoxObject_semantic_symbol* e =
    *(NoxObject_semantic_symbol**)element;

  const NoxObject_token* c =
    (const NoxObject_token*)criteria;

  if (c->start == NULL || e->name_token->start == NULL)
    { return NOX_BOOL_FALSE; }

  if (e->name_len == c->length &&
      strncmp(
        e->name_token->start,
        c->start,
        e->name_len
      ) == 0) { return NOX_BOOL_TRUE; }

  return NOX_BOOL_FALSE;
}
/* --------------------- */

/* ================== */


/* ================================
Auxiliar functions to scope control 
================================ */

static inline NoxObject_semantic_scope*
  NoxSemantic_scope_create
  (NoxObject_semantic_scope* parent,
   size_t depth)
{
  NoxObject_dynamic_array* arr =
    NoxDynaArr_create(
      sizeof(NoxObject_semantic_symbol*),
      NULL, 
      NoxSemantic_symbol_destructor, 
      NoxSemantic_symbol_comparator
    );

  if (arr == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "SEMANTIC SCOPE",
      "create",
      "falha na criação do array de símbolos\n"
    );

    if (NOX_SEMANTIC_CTX != NULL) 
    { NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE; }
    return NULL;
  }

  NoxObject_semantic_scope* sc =
    (NoxObject_semantic_scope*)
    NOX_MEM_ALLOC(sizeof(
      NoxObject_semantic_scope
    ));

  if (sc == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "SEMANTIC SCOPE",
      "create",
      "falha na alocação do novo escopo\n"
    );

    if (NOX_SEMANTIC_CTX != NULL) 
    { NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE; }

    NoxDynaArr_free(arr);
    return NULL; 
  }

  /* Parent can be NULL (global scope), so
  it doesn't need check                 */
  sc->parent = parent;

  sc->depth = depth;
  sc->symbols = arr;
  return sc;
}

/* SemanticScope top getter */
static inline NoxObject_semantic_scope*
  NoxSemantic_scope_top()
{
  if (!NoxSemantic_context_is_valid(NOX_BOOL_TRUE))
    { return NULL; }

  void* get =
    NoxDynaArr_get(
      NOX_SEMANTIC_CTX->scope_stack, 
      NOX_SEMANTIC_CTX->scope_stack->count - 1
    ); 

  NoxObject_semantic_scope* sc = NULL;

  if (get != NULL) {
    sc = *(NoxObject_semantic_scope**)get;
  }

  return sc;
}

/* SemanticScope push function */
static inline Nox_BooleanType
  NoxSemantic_scope_push
  (const NoxObject_semantic_scope* sc) 
{
  if (!NoxSemantic_context_is_valid(NOX_BOOL_FALSE)) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "SEMANTIC PUSH",
      "push",
      "invalid context\n"
    );

    return NOX_BOOL_FALSE; 
  }

  if (sc == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "SEMANTIC PUSH",
      "push",
      "scope = NULL\n"
    );

    return NOX_BOOL_FALSE; 
  }

  if (!NoxDynaArr_push(
    NOX_SEMANTIC_CTX->scope_stack, &sc,
    sizeof(NoxObject_semantic_scope*)
  )) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "SEMANTIC PUSH",
      "push",
      "falha ao fazer 'push' em 'scope_stack'\n"
    );

    return NOX_BOOL_FALSE; 
  }

  return NOX_BOOL_TRUE;
}

static inline Nox_BooleanType
  NoxSemantic_scope_pop()
{
  if (!NoxSemantic_context_is_valid(NOX_BOOL_TRUE))
  { return NOX_BOOL_FALSE; }

  return NoxDynaArr_remove(
    NOX_SEMANTIC_CTX->scope_stack, 
    NOX_SEMANTIC_CTX->scope_stack->count - 1
  );
}



static inline NoxObject_semantic_symbol*
  NoxSemantic_scope_find_in
  ( NoxObject_semantic_scope* scope,
    const NoxObject_token* t)
{
  if (scope == NULL || t == NULL)
    { return NULL; }

  if (!NoxDynaArr_is_valid(scope->symbols))
    { return NULL; }

  int index =  
    NoxDynaArr_find(scope->symbols, t);

  if (index < 0) return NULL;

  return *(NoxObject_semantic_symbol**)
    NoxDynaArr_get(scope->symbols, index);
}


static inline NoxObject_semantic_search_result
  NoxSemantic_scope_resolve(const NoxObject_token* t)
{
  NoxObject_semantic_search_result res;
  res.found = NOX_BOOL_FALSE;
  res.had_fatal = NOX_BOOL_TRUE;
  res.scope = NULL;
  res.symbol = NULL;

  if (!NoxSemantic_context_is_valid(NOX_BOOL_TRUE)) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "SEMANTIC SCOPE",
      "resolve",
      "contexto inválido\n"
    );

    return res; 
  }

  if (t == NULL) { 
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "SEMANTIC SCOPE",
      "resolve",
      "token inválido\n"
    );

    return res; 
  }

  if (NOX_SEMANTIC_CTX->scope_stack->count == 0) { 
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "SEMANTIC SCOPE",
      "resolve",
      "'scope_stack'->count = 0\n"
    );

    return res;
  }

  res.had_fatal = NOX_BOOL_FALSE;
  /* Começa em count (não count - 1): idx = i - 1,
  então o primeiro idx testado é o próprio topo. */
  for (size_t i = NOX_SEMANTIC_CTX->scope_stack->count; 
        i > 0; i--)
  {
    size_t idx = i - 1;

    NoxObject_semantic_scope* sc =
      *(NoxObject_semantic_scope**)
      NoxDynaArr_get(NOX_SEMANTIC_CTX->scope_stack, idx);

    NoxObject_semantic_symbol* symbol =
      NoxSemantic_scope_find_in(sc, t);

    if (symbol != NULL) {
      res.scope = sc;
      res.symbol = symbol;
      res.found = NOX_BOOL_TRUE;
      return res;
    }
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_ERROR,
    "SEMANTIC SCOPE",
    "resolve",
    "símbolo não encontrado na stack\n"
  );

  return res;
}



static inline NoxObject_semantic_declaration_result
NoxSemantic_scope_declare
  (
    NoxObject_token* name_token,
    NoxObject_token* decl_token,
    Nox_ValueType decl_type,
    Nox_BooleanType explicit_type
  )
{
  NoxObject_semantic_declaration_result res;
  res.had_fatal = NOX_BOOL_TRUE;
  res.status = NOX_DECL_RES_ERROR;
  res.symbol = NULL;

  if (!NoxSemantic_context_is_valid(NOX_BOOL_TRUE)) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "SEMANTIC SCOPE",
      "declare",
      "invalid context\n"
    );

    return res;
  }

  if (name_token == NULL) { 
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "SEMANTIC SCOPE",
      "declare",
      "'name_token' = NULL\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    return res;
  }

  
  NoxObject_semantic_scope* top =
    NoxSemantic_scope_top();

  if (top == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "SEMANTIC SCOPE",
      "declare",
      "erro ao coletar 'top'\n"
    );

    NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
    return res;
  }

  NoxObject_semantic_search_result search =
    NoxSemantic_scope_resolve(name_token);

  if (!search.found) {
    // New declaration
    NoxObject_semantic_symbol* symbol =
      NoxSemantic_symbol_create(
        name_token,
        decl_token,
        decl_type,
        explicit_type,
        top->depth
      );

    if (symbol == NULL) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "SEMANTIC SCOPE",
        "declare",
        "'symbol' = NULL\n"
      );
      return res;
    }

    if (!NoxDynaArr_push(
      top->symbols,
      &symbol,
      sizeof(NoxObject_semantic_symbol*)
    )) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "SEMANTIC SCOPE",
        "declare",
        "erro ao fazer push de 'symbol' em 'top->symbols'\n"
      );

      // Destroys symbol
      NoxSemantic_symbol_destroy(symbol);

      NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_TRUE;
      return res;
    }

    res.had_fatal = NOX_BOOL_FALSE;
    res.status = NOX_DECL_RES_DECLARED;
    res.symbol = symbol;
    return res;
  }

  /* '| tipo |' em escopo ancestral é redeclaração,
  mesmo que o símbolo original não tivesse tipo fixo. */
  if (explicit_type &&
      (search.symbol->explicit_type ||
       search.scope != top)) {
    NoxObject_error_note* note = NULL;

    if (search.symbol->declaration_token != NULL) {
      note = NoxError_create_note(
        "first declaration here:",
        search.symbol->declaration_token->line,
        search.symbol->declaration_token->column,
        0
      );
    }

    char msg[128];
    snprintf(
      msg, sizeof(msg),
      "redeclaration of variable \"%.*s\"",
      (int)search.symbol->name_len,
      search.symbol->name_token->start
    );

    NOX_SEMANTIC_DEBUG_LOG(
      NOX_DEBUG_INFO,
      "NAME TOKEN > - Line: %zu | - Column start: %zu | - Column end: %zu\n",
      name_token->line,
      name_token->column,
      name_token->column + name_token->length
    );

    NoxObject_error* e =
      NoxError_create(
        NOX_SEMANTIC_CTX->filename,
        NOX_ERROR_SEMANTIC,
        NOX_ERROR,
        msg,
        name_token->line,
        name_token->column,
        name_token->column + name_token->length,
        note
      );

    if(e == NULL) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "SEMANTIC SCOPE",
        "declare",
        "falha na criação do erro '%s'\n",
        msg
      );

      NoxError_release_note(note);
    }
    else { 
      if (!NoxError_register(NOX_SEMANTIC_CTX->registry, e)) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "SEMANTIC SCOPE",
          "declare",
          "falha no registro do erro '%s'\n",
          msg
        );
      }
      NoxError_free(e); 
    }

    res.had_fatal = NOX_BOOL_FALSE;
    res.status = NOX_DECL_RES_REDECLARED;
    res.symbol = search.symbol;
    return res;
  }

  if (search.scope == top) {
    res.had_fatal = NOX_BOOL_FALSE;
    res.status = NOX_DECL_RES_REASSIGNED;
    res.symbol = search.symbol;
    return res;
  }

  res.had_fatal = NOX_BOOL_FALSE;
  res.status = NOX_DECL_RES_INHERITED;
  res.symbol = search.symbol;
  return res;
}
/* ============================= */


/* =====================
Semantic context control
===================== */

/* ---------------------
NoxDynamicArray auxiliar
--------------------- */
static inline void
NoxSemantic_context_destructor
  (void* element) {
  if (element == NULL) return;

  NoxObject_semantic_scope* sc =
    *(NoxObject_semantic_scope**)
    element;

  NoxDynaArr_free(sc->symbols);
  NOX_MEM_FREE(sc);
}
/* --------------------- */

static inline Nox_BooleanType
  NoxSemantic_context_init(
    const char* filename,
    NoxObject_error_registry* reg
  ) 
{
  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "SEMANTIC CONTEXT",
    "init",
    "inicializando contexto do analisador semântico\n"
  );

  if (filename == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "SEMANTIC CONTEXT",
      "init",
      "registro de erro inválido\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (!NoxError_regarray_is_valid(reg)) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "SEMANTIC CONTEXT",
      "init",
      "registro de erro inválido\n"
    );

    return NOX_BOOL_FALSE;
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "SEMANTIC CONTEXT",
    "init",
    "alocando array de escopos\n"
  );

  /* The scope's array uses default copy
  and comparator operations            */
  NoxObject_dynamic_array* arr =
    NoxDynaArr_create(
      sizeof(NoxObject_semantic_scope*),
      NULL, 
      NoxSemantic_context_destructor, 
      NULL
    );

  if (arr == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "SEMANTIC CONTEXT",
      "init",
      "falha na alocação do array de escopos\n"
    );

    return NOX_BOOL_FALSE;
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "SEMANTIC CONTEXT",
    "init",
    "criando escopo global\n"
  );
  NoxObject_semantic_scope* global_sc =
    NoxSemantic_scope_create(NULL, 0);

  if (global_sc == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "SEMANTIC CONTEXT",
      "init",
      "falha na criação do escopo global\n"
    );

    NoxDynaArr_free(arr);
    return NOX_BOOL_FALSE;
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "SEMANTIC CONTEXT",
    "init",
    "adicionando escopo global ao array de escopos\n"
  );
  if (!NoxDynaArr_push(arr, &global_sc, sizeof(NoxObject_semantic_scope*))) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "SEMANTIC CONTEXT",
      "init",
      "falha na adição do escopo global ao array de escopos\n"
    );

    return NOX_BOOL_FALSE;
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "SEMANTIC CONTEXT",
    "init",
    "alocando contexto principal\n"
  );

  NOX_SEMANTIC_CTX =
    (NoxObject_semantic_context*)
    NOX_MEM_ALLOC(sizeof(
      NoxObject_semantic_context
    ));

  if (NOX_SEMANTIC_CTX == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "SEMANTIC CONTEXT",
      "init",
      "falha na alocação do contexto\n"
    );

    NoxSemantic_scope_pop();
    NoxDynaArr_free(arr);
    return NOX_BOOL_FALSE;
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_TRACE,
    "SEMANTIC CONTEXT",
    "init",
    "configurando contexto\n"
  );
  NOX_SEMANTIC_CTX->filename = filename;

  NOX_SEMANTIC_CTX->loop_depth = 0;
  NOX_SEMANTIC_CTX->registry = reg;
  NOX_SEMANTIC_CTX->scope_stack = arr;

  NOX_SEMANTIC_CTX->had_fatal = NOX_BOOL_FALSE;
  return NOX_BOOL_TRUE;
}


static inline Nox_BooleanType
  NoxSemantic_context_destroy()
{
  if (!NoxSemantic_context_is_valid(NOX_BOOL_FALSE)) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "SEMANTIC CONTEXT",
      "destroy",
      "contexto inválido\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (!NoxDynaArr_free(NOX_SEMANTIC_CTX->scope_stack))
  {
    NOX_DEBUG_LOG(
      NOX_DEBUG_ERROR,
      "SEMANTIC CONTEXT",
      "destroy",
      "falha na liberação da stack de escopos\n"
    );
  }

  NOX_MEM_FREE(NOX_SEMANTIC_CTX);
  return NOX_BOOL_TRUE;
}