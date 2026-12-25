#pragma once

#include "../structures/structures.h"

#include "var.h"
#include "var_table.h"

/* Header destinated only for scope */

// =========== UTILS ===========
static inline const char*
  NoxScopeStack_get_function_name
  (const char* name) {
  const char* prefix = "NoxScopeStack_";
  size_t prefix_len = strlen(prefix);

  if (strncmp(name, prefix, prefix_len) == 0) 
    { return name + prefix_len; }
  return name;
}

#define NOX_SCOPESTACK_DEBUG_LOG(level, ...) \
do { \
  NOX_DEBUG_LOG(level, "SCOPE STACK", \
    NoxScopeStack_get_function_name(__func__), \
    __VA_ARGS__ \
  ); \
} while (0)


static inline Nox_BooleanType
  NoxScopeStack_is_valid(
    NoxObject_scope_stack_context* ctx
  ) {
  if (ctx == NULL) {
    NOX_SCOPESTACK_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "context = NULL\n"
    );

    return NOX_BOOL_FALSE;
  }

  if (!NoxDynaArr_is_valid(ctx->stack)) {
    NOX_SCOPESTACK_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid stack\n"
    );
    return NOX_BOOL_FALSE; 
  }

  if (!NoxDynaArr_is_valid(ctx->pool)) {
    NOX_SCOPESTACK_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid pool\n"
    );
    return NOX_BOOL_FALSE;
  }

  return NOX_BOOL_TRUE;
}

static inline void
  NoxScopeStack_destructor
  (void* element) {
  NoxObject_hash_table** t =
    (NoxObject_hash_table**)element;

  NoxHashTable_free(*t);
  *t = NULL;
}

// =============================


static inline NoxObject_scope_stack_context*
  NoxScopeStack_create()
{
  NoxObject_dynamic_array* stack =
    NoxDynaArr_create(
      sizeof(NoxObject_hash_table*),
      NULL,
      NoxScopeStack_destructor,
      NULL
    );

  if (stack == NULL) {
    NOX_SCOPESTACK_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to create stack\n"
    );

    return NULL;
  }

  NoxObject_dynamic_array* pool =
    NoxDynaArr_create(
      sizeof(NoxObject_hash_table*),
      NULL,
      NoxScopeStack_destructor,
      NULL
    );

  if (pool == NULL) {
    NOX_SCOPESTACK_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to create pool\n"
    );

    NoxDynaArr_free(stack);
    return NULL;
  }

  NoxObject_scope_stack_context* ctx =
    (NoxObject_scope_stack_context*)
    NOX_MEM_ALLOC(sizeof(
      NoxObject_scope_stack_context
    ));

  if (ctx == NULL) {
    NOX_SCOPESTACK_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to allocate context\n"
    );

    NoxDynaArr_free(pool);
    NoxDynaArr_free(stack);
    return NULL;
  }

  ctx->stack = stack;
  ctx->pool = pool;
  ctx->top = NULL;
  return ctx;
}

static inline Nox_BooleanType
NoxScopeStack_destroy
  (NoxObject_scope_stack_context* ctx) {
  if (!NoxScopeStack_is_valid(ctx)) {
    NOX_SCOPESTACK_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "propagation: invalid context\n"
    );

    return NOX_BOOL_FALSE;
  }

  Nox_BooleanType stack =
    NoxDynaArr_free(ctx->stack);

  Nox_BooleanType pool =
    NoxDynaArr_free(ctx->pool);

  // ctx->top is a shared pointer from stack

  Nox_BooleanType ok = NOX_BOOL_TRUE;

  if (!stack) {
    NOX_SCOPESTACK_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to release stack\n"
    );

    ok = NOX_BOOL_FALSE;
  }

  if (!pool) {
    NOX_SCOPESTACK_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to release pool\n"
    );

    ok = NOX_BOOL_FALSE;
  }

  NOX_MEM_FREE(ctx);

  return ok;
}


static inline NoxObject_hash_table*
  NoxScopeStack_top
    (NoxObject_scope_stack_context* ctx) 
{
  if (!NoxScopeStack_is_valid(ctx)) {
    NOX_SCOPESTACK_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid scope stack\n"
    );

    return NULL;
  }

  ctx->top = NULL;

  if (ctx->stack->count == 0) {
    return NULL;
  }

  NoxObject_hash_table** p =
    (NoxObject_hash_table**)
    NoxDynaArr_get(
      ctx->stack,
      ctx->stack->count - 1
    );

  if (p == NULL || *p == NULL)
    { return NULL; }

  ctx->top = *p;

  return *p; // Deref
}


/*
- Notas:
  * Sucesso: a stack ASSUME a posse; o pop/cleanup libera.
  * Falha: NÃO assume; quem chamou deve
    NoxHashTable_free(table).
*/
/*
- Função: NoxScopeStack_push

- Parâmetros:
  @ctx        - Contexto do executor
  @table    - Tabela a ser empilhada

- Objetivo:
Colocar @table no topo da pilha de escopos e
atualizar @ctx .

- Retorno:
  Booleano (Nox_BooleanType)
  * NOX_BOOL_TRUE
  ! NOX_BOOL_FALSE

- Notas (contrato de posse):
  * SUCESSO: a pilha ASSUME a posse; quem libera é
    NoxScopeStack_pop (via recycle/free) ou o
    cleanup final. NÃO chame free(table) depois.
  * FALHA: a posse NÃO muda; quem chamou deve
    NoxHashTable_free(table).
*/
static inline Nox_BooleanType
  NoxScopeStack_push
    (
      NoxObject_scope_stack_context* ctx,
      NoxObject_hash_table* table
    )
{
  if (ctx == NULL ||
      !NoxScopeStack_is_valid(ctx) ||
      !NoxHashTable_is_valid(table)
    )
    { return NOX_BOOL_FALSE; }

  if (!NoxDynaArr_push(
    ctx->stack,
    &table,
    sizeof(NoxObject_hash_table*)
  )) { return NOX_BOOL_FALSE; }

  ctx->top = table;
  return NOX_BOOL_TRUE;
}


/*
Pega uma tabela vazia da pool de reuso; se não
houver, cria uma nova já com a chave compartilhada.

- Contrato de posse:
  * SUCESSO: devolve @t sem dono; quem chamou passa a
    ser dono e deve NoxScopeStack_push(t) (stack assume)
    ou NoxHashTable_free(t) se desistir.
  * FALHA: devolve NULL; nenhuma posse é transferida.
*/
static inline NoxObject_hash_table*
  NoxScopeStack_acquire(
    NoxObject_scope_stack_context* ctx
  )
{
  if (!NoxScopeStack_is_valid(ctx)) {
    NOX_SCOPESTACK_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid scope stack\n"
    );

    return NULL;
  }

  if (ctx->pool->count > 0) {
    NoxObject_hash_table* t = NULL;
    if (!NoxDynaArr_detach(
      ctx->pool,
      ctx->pool->count - 1,
      &t
    )) {
      NOX_SCOPESTACK_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "cannot detach table from pool\n"
      );

      return NULL;
    }
    return t;
  }

  // Sempre sincroniza ctx->top via top() antes de ler.
  NoxObject_hash_table* top =
    NoxScopeStack_top(ctx);

  if (top == NULL) {
    NOX_SCOPESTACK_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to get top hashtable\n"
    );

    return NULL;
  }

  return NoxHashTable_create(
    4,
    top->bucket_size,
    top->max_bucket_size,
    top->hash_key
  );
}


/*
Esvazia os nós mas mantém buckets/capacity e guarda
a tabela na POOL (nunca na stack ativa). Se não puder
reutilizar, libera.

- Contrato de posse:
  * ASSUME a posse de @t em todos os caminhos: a pool
    passa a ser dona, ou a tabela é liberada aqui.
    NÃO chame NoxHashTable_free(t) depois.
*/
static inline void
  NoxScopeStack_recycle
  (NoxObject_scope_stack_context* ctx,
    NoxObject_hash_table* t)
{
  if (t == NULL) { 
    NOX_SCOPESTACK_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "table = NULL\n"
    );

    return;
  }

  if (!NoxHashTable_reset(t)) {
    NOX_SCOPESTACK_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "cannot reset table\n"
    );

    NoxHashTable_free(t);
    return;
  }

  if (!NoxScopeStack_is_valid(ctx)) {
    NOX_SCOPESTACK_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid scope stack\n"
    );

    NoxHashTable_free(t);
    return;
  }

  if (!NoxDynaArr_push(
    ctx->pool,
    &t,
    sizeof(NoxObject_hash_table*)
  )) {
    NOX_SCOPESTACK_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "failed to push table to pool\n"
    );

    NoxHashTable_free(t);
  }

  return;
}


/*
Remove o escopo do topo da stack ativa e devolve a
tabela à pool para reutilização. O escopo global
(último restante) não pode ser removido.

- Contrato de posse:
  * A stack deixa de ser dona de @t; recycle() assume
    e envia @t para a pool (ou libera).
*/
static inline Nox_BooleanType
  NoxScopeStack_pop
    (NoxObject_scope_stack_context* ctx)
{
  if (!NoxScopeStack_is_valid(ctx)) {
    NOX_SCOPESTACK_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid scope stack\n"
    );

    return NOX_BOOL_FALSE;
  }

  // Evita underflow de size_t e protege o escopo global.
  if (ctx->stack->count <= 1) {
    NOX_SCOPESTACK_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "cannot pop global scope (stack count <= 1)\n"
    );

    return NOX_BOOL_FALSE;
  }

  NoxObject_hash_table* t = NULL;
  if (!NoxDynaArr_detach(
    ctx->stack,
    ctx->stack->count - 1,
    &t
  )) {
    NOX_SCOPESTACK_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "detach failed\n"
    );

    return NOX_BOOL_FALSE;
  }

  // A tabela volta pra pool em vez de ser destruída
  NoxScopeStack_recycle(ctx, t);

  // Sincroniza top com o novo topo da stack ativa.
  ctx->top = NoxScopeStack_top(ctx);

  return NOX_BOOL_TRUE;
}


static inline NoxObject_scope_stack_result
  NoxScopeStack_get_owner(
    NoxObject_scope_stack_context* ctx,
    const char* name
  ){

  NoxObject_scope_stack_result res;
  res.found = NOX_BOOL_FALSE;
  res.var = NULL;
  res.table = NULL;

  // Never pass a null key to strlen() before any lookup.
  if (name == NULL) {
    NOX_SCOPESTACK_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "name = NULL\n"
    );

    return res;
  }

  if (!NoxScopeStack_is_valid(ctx)) {
    NOX_SCOPESTACK_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "invalid scope stack\n"
    );

    return res;
  } 

  if (ctx->stack->count == 0) {
    NOX_SCOPESTACK_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "stack count = 0\n"
    );

    return res;
  }

  /*
  Todas as tabelas usam a mesma chave (a do context),
  então o SipHash é feito UMA vez aqui. Dentro do
  loop só sobra o cálculo do bucket (hash % capacity).
  */
  NoxObject_hash_table* top =
    NoxScopeStack_top(ctx);

  if (top == NULL)
    { return res; }

  uint64_t hash = NoxHashTable_hash(
    top, name, strlen(name)
  );

  for (
    size_t i = ctx->stack->count; 
    i-- > 0;
  ) {
    NoxObject_hash_table** t =
      (NoxObject_hash_table**) \
      NoxDynaArr_get(ctx->stack, i);

    if (t == NULL || *t == NULL)
      { continue; }

    // Reaproveita o hash calculado antes do loop
    NoxLangObject_variable* v =
      NoxHashTable_get_by_hash(*t, name, hash);
    if (v != NULL) {
      res.var = v;
      res.table = *t;
      res.found = NOX_BOOL_TRUE;
      return res;
    }
  }

  return res;
}