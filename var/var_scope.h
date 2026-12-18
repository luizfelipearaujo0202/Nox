#pragma once

#include "../structures/structures.h"
#include "../structures/exec_structures.h"

#include "var.h"
#include "var_table.h"

/* Header destinated only for scope */

// =========== UTILS ===========
static inline Nox_BooleanType
  NoxExec_context_is_valid(
    NoxObject_exec_context* c
  );

static inline Nox_BooleanType
  NoxScopeStack_is_valid
  (NoxObject_dynamic_array* arr) {
  if (!NoxDynaArr_is_valid(arr))
    { return NOX_BOOL_FALSE; }

  if (arr->count < 1) 
    { return NOX_BOOL_FALSE; }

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


static inline NoxObject_dynamic_array*
  NoxScopeStack_create()
{
  return NoxDynaArr_create(
    sizeof(NoxObject_hash_table*),
    NULL,
    NoxScopeStack_destructor,
    NULL
  );
}


static inline NoxObject_hash_table*
  NoxScopeStack_top
    (NoxObject_exec_context* c) 
{
  if (!NoxExec_context_is_valid(c))
    { return NULL; }

  NoxObject_hash_table** p =
    (NoxObject_hash_table**)
    NoxDynaArr_get(
      c->scope,
      c->scope->count - 1
    );

  if (p == NULL || *p == NULL)
    { return NULL; }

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
  @c        - Contexto do executor
  @table    - Tabela a ser empilhada

- Objetivo:
Colocar @table no topo da pilha de escopos e
atualizar @c->table.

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
      NoxObject_exec_context* c,
      NoxObject_hash_table* table
    )
{
  if (c == NULL ||
      c->scope == NULL ||
      !NoxDynaArr_is_valid(c->scope) ||
      !NoxHashTable_is_valid(table)
    )
    { return NOX_BOOL_FALSE; }

  if (!NoxDynaArr_push(
    c->scope,
    &table,
    sizeof(NoxObject_hash_table*)
  )) { return NOX_BOOL_FALSE; }

  c->table = NoxScopeStack_top(c);

  return NOX_BOOL_TRUE;
}


/*
Pega uma tabela vazia da pool de reuso; se não
houver, cria uma nova já com a chave compartilhada.
*/
static inline NoxObject_hash_table*
  NoxScopeStack_acquire(NoxObject_exec_context* c)
{
  if (c == NULL)
    { return NULL; }

  if (
    NoxDynaArr_is_valid(c->scope_pool) &&
    c->scope_pool->count > 0
  ) {
    NoxObject_hash_table* t = NULL;
    if (!NoxDynaArr_detach(
      c->scope_pool,
      c->scope_pool->count - 1,
      &t
    )) { return NULL; }
    return t;
  }

  return NoxHashTable_create(
    4,
    (c->table != NULL) ? c->table->bucket_size : 4,
    (c->table != NULL) ? c->table->max_bucket_size : 10,
    c->unique_hashtable_key
  );
}


/*
Esvazia os nós mas mantém buckets/capacity e guarda
a tabela na pool. Se não couber na pool, libera.
*/
static inline void
  NoxScopeStack_recycle
    (NoxObject_exec_context* c, NoxObject_hash_table* t)
{
  if (t == NULL)
    { return; }

  if (!NoxHashTable_reset(t)) {
    // reset() and free() share the same validity gate, so
    // free() cannot clean the buckets either here. Release
    // the struct directly instead of a second failed call.
    NOX_MEM_FREE(t);
    return;
  }

  if (
    c != NULL &&
    NoxDynaArr_is_valid(c->scope_pool) &&
    NoxDynaArr_push(
      c->scope_pool, &t, sizeof(NoxObject_hash_table*)
    )
  ) { return; }

  NoxHashTable_free(t);
}


static inline Nox_BooleanType
  NoxScopeStack_pop
    (NoxObject_exec_context* c)
{
  if (!NoxExec_context_is_valid(c))
    { return NOX_BOOL_FALSE; }

  NoxObject_hash_table* t = NULL;
  if (!NoxDynaArr_detach(
    c->scope,
    c->scope->count - 1,
    &t
  )) { return NOX_BOOL_FALSE; }

  // A tabela volta pra pool em vez de ser destruída
  NoxScopeStack_recycle(c, t);

  c->table = NoxScopeStack_top(c);
  return NOX_BOOL_TRUE;
}


static inline NoxObject_scope_stack_result
  NoxScopeStack_get_owner(
    NoxObject_exec_context* c,
    const char* name
  ){

  NoxObject_scope_stack_result res;
  res.found = NOX_BOOL_FALSE;
  res.var = NULL;
  res.table = NULL;

  // Never pass a null key to strlen() before any lookup.
  if (name == NULL)
    { return res; }

  if (!NoxExec_context_is_valid(c))
    { return res; }

  if (c->scope->count == 0)
    { return res; }

  /*
  Todas as tabelas usam a mesma chave (a do context),
  então o SipHash é feito UMA vez aqui. Dentro do
  loop só sobra o cálculo do bucket (hash % capacity).
  */
  uint64_t hash = NoxHashTable_hash(
    c->table, name, strlen(name)
  );

  for (
    size_t i = c->scope->count; 
    i-- > 0;
  ) {
    NoxObject_hash_table** t =
      (NoxObject_hash_table**) \
      NoxDynaArr_get(c->scope, i);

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