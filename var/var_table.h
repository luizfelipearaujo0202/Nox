#pragma once
// parser/var/var_table.h

#include "var.h"
#include "../structures/structures.h"
#include "../aux_files/mem_logger.h"

#include <string.h>
#include <stdint.h>
#include <stdio.h>

#define NOX_MAX_REHASH_ATTEMPTS 3

#define NOX_HASHTABLE_HASH_ROTL64(x, b) \
    (((x) << (b)) | ((x) >> (64 - (b))))
#define NOX_HASHTABLE_SIPROUND           \
  do {                                    \
    v0 += v1; v1 =                        \
      NOX_HASHTABLE_HASH_ROTL64(v1, 13); \
    v1 ^= v0; v0 =                        \
      NOX_HASHTABLE_HASH_ROTL64(v0, 32); \
    v2 += v3; v3 =                        \
      NOX_HASHTABLE_HASH_ROTL64(v3, 16); \
    v3 ^= v2;                             \
    v0 += v3; v3 =                        \
      NOX_HASHTABLE_HASH_ROTL64(v3, 21); \
    v3 ^= v0;                             \
    v2 += v1; v1 =                        \
      NOX_HASHTABLE_HASH_ROTL64(v1, 17); \
    v1 ^= v2; v2 =                        \
      NOX_HASHTABLE_HASH_ROTL64(v2, 32); \
  } while(0)


// Shared finalization: the empty-input path can finish
// the digest without ever forming an end pointer.
static inline uint64_t
  NoxHashTable_hash_finish(
    uint64_t v0,
    uint64_t v1,
    uint64_t v2,
    uint64_t v3,
    uint64_t b
  ) {
  v3 ^= b;
  NOX_HASHTABLE_SIPROUND; // 2 rounds
  NOX_HASHTABLE_SIPROUND;
  v0 ^= b;

  // end (4 rounds)
  v2 ^= 0xff;
  NOX_HASHTABLE_SIPROUND;
  NOX_HASHTABLE_SIPROUND;
  NOX_HASHTABLE_SIPROUND;
  NOX_HASHTABLE_SIPROUND;

  return v0 ^ v1 ^ v2 ^ v3;
}


static inline Nox_BooleanType
  NoxHashTable_is_valid
    (const NoxObject_hash_table* t) {
  if (t == NULL)  
    { return NOX_BOOL_FALSE; }

  else if (
    t->buckets == NULL &&
    (t->capacity > 0 || t->count > 0)
  ) { return NOX_BOOL_FALSE; }

  else if (t->buckets != NULL && 
    t->capacity == 0)
    { return NOX_BOOL_FALSE; }

  else if (t->count > t->capacity)
    { return NOX_BOOL_FALSE; }
  return NOX_BOOL_TRUE;
}


/* ============= SEED GENERATOR ============= */

#if defined(_WIN32)
  #include <windows.h>
  #include <bcrypt.h>
  // Se compilar no MSVC, já linka a lib automaticamente
  #if defined(_MSC_VER)
    #pragma comment(lib, "bcrypt.lib")
  #else
    #error "NOX: Variable hashtable needs flag -libcrypt at compilation"
  #endif
#elif defined(__APPLE__) || defined(__FreeBSD__) || defined(__OpenBSD__) || defined(__NetBSD__)
  #include <stdlib.h> // Para arc4random_buf
#elif defined(__linux__)
  #include <sys/random.h> // Para getrandom
#endif

static inline void 
  NoxHashTable_gen_seed(
    uint8_t out[16], 
    const void* entropy_ptr
) {
  int success = 0;

#if defined(_WIN32)
  // API moderna de criptografia do Windows (Vista+)
  if (BCryptGenRandom(
      NULL, out, 16, 
      BCRYPT_USE_SYSTEM_PREFERRED_RNG
    ) == 0) {
    success = 1;
  }
#elif defined(__APPLE__) || \
      defined(__FreeBSD__) || \
      defined(__OpenBSD__) || \
      defined(__NetBSD__)
  // macOS e BSDs garantem sucesso sem falhas
  arc4random_buf(out, 16);
  success = 1;
#elif defined(__linux__)
  // Syscall direta no Linux (não precisa abrir /dev/urandom)
  ssize_t res = getrandom(out, 16, 0);
  if (res == 16) {
    success = 1;
  }
#endif

  // Fallback portátil caso o SO falhe ou seja 
  // uma plataforma desconhecida
  if (!success) {
    uint64_t s1 = 
      (uint64_t)(uintptr_t)entropy_ptr ^ \
      (uint64_t)time(NULL);

    uint64_t s2 = 
      (uint64_t)clock() ^ \
      0x9e3779b97f4a7c15ULL;

    // Mistura simples estilo SplitMix64 
    // para espalhar os bits
    for (int i = 0; i < 8; i++) {
      s1 += 0x9e3779b97f4a7c15ULL;

      uint64_t z1 = (s1 ^ (s1 >> 30)) * \
        0xbf58476d1ce4e5b9ULL;

      out[i] = (uint8_t)((z1 ^ (z1 >> 27)) >> (i * 8));


      s2 += 0x9e3779b97f4a7c15ULL;

      uint64_t z2 = (s2 ^ (s2 >> 30)) * \
        0x94d049bb133111ebULL;

      out[i + 8] = (uint8_t)((z2 ^ (z2 >> 27)) >> (i * 8));
    }
  }
}
/* ========================================== */

// Siphash 2-4
static inline uint64_t
  NoxHashTable_hash(
    NoxObject_hash_table* t,
    const void* data,
    size_t len
  )
{
  const unsigned char* in = 
    (const unsigned char*)data;

  // k0 and k1
  uint64_t k0 = 0;
  uint64_t k1 = 0;

  if (t->k0 == 0 && t->k1 == 0) {
    for (int i = 0; i < 16; i++) {
      if (i < 8) {
        k0 |= ((uint64_t)t->hash_key[i]) << (8 * i);
      } else {
        k1 |= ((uint64_t)t->hash_key[i]) << (8 * (i - 8));
      }
    }

    t->k0 = k0;
    t->k1 = k1;
  }
  else {
    k0 = t->k0;
    k1 = t->k1;
  }

  // constant initializers
  uint64_t v0 = k0 ^ 0x736f6d6570737564ULL;
  uint64_t v1 = k1 ^ 0x646f72616e646f6dULL;
  uint64_t v2 = k0 ^ 0x6c7967656e657261ULL;
  uint64_t v3 = k1 ^ 0x7465646279746573ULL;

  uint64_t b = ((uint64_t)len) << 56;
  const size_t left = len & 7;

  // A NULL base with len == 0 must not enter pointer
  // arithmetic: even +0/-0 on NULL is UB in C11.
  if (len == 0)
    { return NoxHashTable_hash_finish(v0, v1, v2, v3, b); }

  const unsigned char* end = in + len - left;

  // 8 byte per block processing
  for (; in != end; in += 8) {
    uint64_t m;
    // loads 8 little-endian bytes in a safe way
    m = 
    (uint64_t)in[0] | ((uint64_t)in[1] << 8) |
    ((uint64_t)in[2] << 16) | ((uint64_t)in[3] << 24) |
    ((uint64_t)in[4] << 32) | ((uint64_t)in[5] << 40) |
    ((uint64_t)in[6] << 48) | ((uint64_t)in[7] << 56);

    v3 ^= m;
    NOX_HASHTABLE_SIPROUND; // 2 rounds
    NOX_HASHTABLE_SIPROUND;
    v0 ^= m;
  }

  // Last block processing
  uint64_t last = 0;
  switch (left) {
    case 7: last |= ((uint64_t)in[6]) << 48; // fallthrough
    case 6: last |= ((uint64_t)in[5]) << 40; // fallthrough
    case 5: last |= ((uint64_t)in[4]) << 32; // fallthrough
    case 4: last |= ((uint64_t)in[3]) << 24; // fallthrough
    case 3: last |= ((uint64_t)in[2]) << 16; // fallthrough
    case 2: last |= ((uint64_t)in[1]) << 8;  // fallthrough
    case 1: last |= ((uint64_t)in[0]);
  }

  b |= last;
  return NoxHashTable_hash_finish(v0, v1, v2, v3, b);
}


static inline size_t
  NoxHashTable_get_bucket
    ( NoxObject_hash_table* t,
      const char* key) {
  if (t->capacity == 0)
    { return SIZE_MAX; }
  return \
    NoxHashTable_hash(t, key, strlen(key))
    % t->capacity;
}


/*
Mesma busca de NoxHashTable_get, mas recebe
o SipHash já calculado. Como todas as tabelas
compartilham a mesma chave, o hash pode ser feito
uma única vez antes de percorrer os escopos.
*/
static inline NoxLangObject_variable*
  NoxHashTable_get_by_hash(
    NoxObject_hash_table* t,
    const char* name,
    size_t hash
  ) {
  if (!NoxHashTable_is_valid(t) ||
      name == NULL ||
      t->capacity == 0)
    { return NULL; }

  size_t index = hash % t->capacity;
  NoxLangObject_variable* current = t->buckets[index];

  while (current != NULL) {
    if (strcmp(current->name, name) == 0)
      { return current; }
    current = current->next;
  }

  return NULL;
}



static inline Nox_BooleanType
  NoxHashTable_clear
    (NoxObject_hash_table* t)
  {
    if (!NoxHashTable_is_valid(t))
      { return NOX_BOOL_FALSE; }

    for (size_t i = 0; i < t->capacity; i++) {
      NoxLangObject_variable* current =
        t->buckets[i];

      while (current != NULL) {
        NoxLangObject_variable* next = 
          current->next;
        NOX_MEM_FREE(current->name);

        NoxLang_value_release(current->value);

        NOX_MEM_FREE(current);
        current = next;
      }
    }

    NOX_MEM_FREE(t->buckets);
    t->buckets = NULL;
    t->capacity = 0;
    t->count = 0;

    return NOX_BOOL_TRUE;
  }


/*
Limpa só as variáveis e mantém os buckets/capacity.
É isso que permite reciclar a tabela sem malloc/free.
*/
static inline Nox_BooleanType
  NoxHashTable_reset
    (NoxObject_hash_table* t)
  {
    if (!NoxHashTable_is_valid(t))
      { return NOX_BOOL_FALSE; }

    for (size_t i = 0; i < t->capacity; i++) {
      NoxLangObject_variable* current = t->buckets[i];

      while (current != NULL) {
        NoxLangObject_variable* next = current->next;
        NOX_MEM_FREE(current->name);

        NoxLang_value_release(current->value);

        NOX_MEM_FREE(current);
        current = next;
      }
      t->buckets[i] = NULL;
    }

    t->count = 0;
    return NOX_BOOL_TRUE;
  }

static inline Nox_BooleanType
  NoxHashTable_free
    (NoxObject_hash_table* t)
  {
    Nox_BooleanType ok =
      NoxHashTable_clear(t);

    // A failed clear cannot be retried safely, but the
    // struct itself must not outlive this call.
    NOX_MEM_FREE(t);
    return ok;
  }



static inline Nox_BooleanType
  NoxHashTable_realloc
    (NoxObject_hash_table* t,
      const size_t capacity)
{
  if (!NoxHashTable_is_valid(t))
    { return NOX_BOOL_FALSE; }

  size_t cap = capacity;

  if (cap == 0)
    { cap = (t->capacity == 0) ? 4 : t->capacity * 2; }

  if (cap < t->capacity ||
      cap > SIZE_MAX / sizeof(NoxLangObject_variable*))
    { return NOX_BOOL_FALSE; }

  if (cap == t->capacity)
    { return NOX_BOOL_TRUE; }

  void* data = NOX_MEM_REALLOC(
    t->buckets,
    cap * sizeof(NoxLangObject_variable*)
  );

  if (data == NULL)
    { return NOX_BOOL_FALSE; }

  t->buckets = (NoxLangObject_variable**)data;

  for (size_t i = t->capacity; i < cap; i++)
    { t->buckets[i] = NULL; }

  t->capacity = cap;

  return NOX_BOOL_TRUE;
}



// Forward declaration for create's use
static inline Nox_BooleanType
  NoxHashTable_resize
    (NoxObject_hash_table* t, size_t size);
// -----
static inline NoxObject_hash_table*
  NoxHashTable_create(
    const size_t capacity,
    const size_t initial_bucket_size,
    const size_t max_bucket_size,
    const uint8_t initial_hash_key[16]
  ) 
{
  // Normalize first: 0 is a request for the default size.
  const size_t bucket_size =
    (initial_bucket_size == 0) ? 4 : initial_bucket_size;

  if (max_bucket_size == 0 ||
      bucket_size > max_bucket_size)
    { return NULL; }

  NoxObject_hash_table* table = 
    (NoxObject_hash_table*)NOX_MEM_ALLOC \
      (sizeof(NoxObject_hash_table));

  if (table == NULL)
    { return NULL; }

  table->buckets = NULL;
  table->capacity = 0;
  table->count = 0;
  table->bucket_size = bucket_size;
  table->max_bucket_size = max_bucket_size;

  /*
  NoxHashTable_hash derives k0/k1 lazily while
  both are zero, so they MUST start zeroed here.
  */
  table->k0 = 0;
  table->k1 = 0;

  // Random bytes to initialize the 16 bytes key
  // of hash function *if* initial hash key == 0.
  // Otherwise COPY the shared VM key: NOX_MEM_ALLOC
  // uses malloc and does NOT zero the memory.
  if (initial_hash_key == 0) {
    NoxHashTable_gen_seed(
      table->hash_key, table
    );
  }
  else {
    memcpy(
      table->hash_key, initial_hash_key, 16
    );
  }

  // Default table capacity: 4
  if (!NoxHashTable_realloc(table, capacity))
    { NOX_MEM_FREE(table);
      return NULL; }

  return table;
}


static inline Nox_BooleanType
  NoxHashTable_resize
    (NoxObject_hash_table* t,
      size_t size)
{
  if (!NoxHashTable_is_valid(t) ||
      t->capacity == 0 ||
      size == 0 ||
      size < t->count)
    { return NOX_BOOL_FALSE; }

  if (size == t->capacity)
    { return NOX_BOOL_TRUE; }

  if (size > SIZE_MAX / sizeof(NoxLangObject_variable*) ||
      t->capacity > SIZE_MAX / sizeof(NoxLangObject_variable*))
    { return NOX_BOOL_FALSE; }

  size_t attempt_size = size;

  for (int attempt = 0; attempt < NOX_MAX_REHASH_ATTEMPTS; attempt++) {
    NoxObject_hash_table* new_t =
      NoxHashTable_create(
        attempt_size,
        t->bucket_size,
        t->max_bucket_size,
        t->hash_key // reuses the key
      );

    if (new_t == NULL)
      { return NOX_BOOL_FALSE; }

    Nox_BooleanType failed =
      NOX_BOOL_FALSE;

    for (size_t i = 0; i < t->capacity && !failed; i++) {

      NoxLangObject_variable* old_current = t->buckets[i];

      while (old_current != NULL) {

        // Node allocation and data copy
        NoxLangObject_variable* node =
          NoxLang_create(
            old_current->name,
            old_current->value,
            old_current->explicit_type,
            old_current->declared_type,
            old_current->declaration_token,
            old_current->token,
            NULL
          );

        if (node == NULL) {
          failed = NOX_BOOL_TRUE;
          break;
        }

        /*
        If bucket_count hits max_bucket_size,
          it tries again
        If all attempts done, returns false
        */

        size_t index =
          NoxHashTable_get_bucket(
            new_t,
            old_current->name
          );

        if (index == SIZE_MAX) {
          NoxLang_free_single(node);
          failed = NOX_BOOL_TRUE;
          break;
        }

        /*
        Principal logic.
        if new bucket is empty, it puts the node at first
          position
        else it adds the node at the last position
        */

        NoxLangObject_variable* current = new_t->buckets[index];
        size_t bucket_count = 0;

        while (current != NULL) {
          bucket_count++;
          current = current->next;
        }

        if (bucket_count >= new_t->max_bucket_size) {
          NoxLang_free_single(node);
          failed = NOX_BOOL_TRUE;
          break;
        }

        if (new_t->buckets[index] == NULL) {
          new_t->buckets[index] = node;
          new_t->count++;
        }
        else {
          current = new_t->buckets[index];

          while (current->next != NULL)
            { current = current->next; }

          current->next = node;
        }

        old_current = old_current->next;
      }
    }

    if (failed) {
      NoxHashTable_clear(new_t);
      NOX_MEM_FREE(new_t);

      /*
      repetir o mesmo tamanho não muda a
      colisão; crescer dá uma distribuição realmente nova.
      Se o dobro estoura size_t ou o limite do alocador,
      não existe tentativa útil seguinte e saímos daqui.
      */
      if (attempt_size > SIZE_MAX / 2)
        { break; }

      attempt_size *= 2;
      if (attempt_size > SIZE_MAX / sizeof(NoxLangObject_variable*))
        { break; }

      continue;
    }

    // Data transfer of 'new_t' to 't'
    NoxHashTable_clear(t);

    t->buckets = new_t->buckets;
    new_t->buckets = NULL;

    t->capacity = new_t->capacity;
    t->count = new_t->count;
    for (int i = 0; i < 16; i++) {
      t->hash_key[i] = new_t->hash_key[i];
    }

    t->k0 = new_t->k0;
    t->k1 = new_t->k1;

    NOX_MEM_FREE(new_t);

    return NOX_BOOL_TRUE;
  }

  return NOX_BOOL_FALSE;
}

static inline Nox_BooleanType
  NoxHashTable_insert
    (NoxObject_hash_table* t, const NoxLangObject_variable* var)
{
    if (!NoxHashTable_is_valid(t) ||
        t->capacity == 0 ||
        var == NULL || var->name == NULL ||
        var->value == NULL)
        return NOX_BOOL_FALSE;

    NoxLangObject_variable* found = NULL;
    NoxLangObject_variable* current = NULL;
    NoxLangObject_variable* last = NULL;
    size_t bucket_count = 0;
    size_t index = 0;

    // Search, rehash and search again if necessary
    for (int i = 0; i <= NOX_MAX_REHASH_ATTEMPTS; i++) {
        index = NoxHashTable_get_bucket(t, var->name);
        if (index == SIZE_MAX) return NOX_BOOL_FALSE;
        current = t->buckets[index];

        found = NULL;
        last = NULL;
        bucket_count = 0;

        while (current != NULL) {
            if (strcmp(var->name, current->name) == 0) {
                found = current;
                break;
            }

            last = current;
            bucket_count++;
            current = current->next;
        }

        // Existing name: update its value
        if (found != NULL) {
            NoxLangObject_value* v = NoxLang_value_create(
                var->value->type,
                var->value->data
            );

            if (v == NULL)
                return NOX_BOOL_FALSE;

            NoxLang_value_release(found->value);
            found->value = v;
            found->explicit_type = var->explicit_type;
            found->declared_type = var->declared_type;

            if (var->explicit_type) {
              found->token = var->token;
            }

            return NOX_BOOL_TRUE;
        }

        // Enough room: stop searching
        if (bucket_count < t->bucket_size)
            break;

        /*
        a última passagem não redimensiona
        mais, mas ainda refaz a busca na tabela atual. Depois
        de um resize, 'index' e 'last' velhos apontam para nós
        liberados; reaproveitá-los seria use-after-free.
        */
        if (i == NOX_MAX_REHASH_ATTEMPTS)
            break;

        // Avoid capacity overflow
        if (t->capacity > SIZE_MAX / 2)
            { break; }

        if (!NoxHashTable_resize(t, t->capacity * 2))
            { break; }
    }

    // Check hard bucket limit
    if (bucket_count >= t->max_bucket_size)
        return NOX_BOOL_FALSE;

    // Create new node
    NoxLangObject_variable* node =
      NoxLang_create(
        var->name,
        var->value,
        var->explicit_type,
        var->declared_type,
        var->declaration_token,
        var->token,
        NULL
      );

    if (node == NULL)
        return NOX_BOOL_FALSE;

    // Insert into bucket
    if (last == NULL) {
      t->buckets[index] = node;
      t->count++;
    }
    else {
      last->next = node;
    }

    return NOX_BOOL_TRUE;
}


static inline NoxLangObject_variable*
  NoxHashTable_get(
    NoxObject_hash_table* t,
    const char* name
  ) {
  if (!NoxHashTable_is_valid(t) ||
      name == NULL) 
    { return NULL; }

  size_t index = 
    NoxHashTable_get_bucket(t, name);
  if (index == SIZE_MAX) return NULL;

  NoxLangObject_variable* current = t->buckets[index];

  while(current != NULL) {
    if (strcmp(current->name, name) == 0) 
      { return current; }
    current = current->next;
  }

  return NULL;
}



static inline Nox_BooleanType
  NoxHashTable_remove(
    NoxObject_hash_table* t,
    const char* name
  ) {
    if (!NoxHashTable_is_valid(t) ||
        name == NULL) 
      { return NOX_BOOL_FALSE; }
    if (t->capacity == 0)
      { return NOX_BOOL_FALSE; }
    if (t->count == 0)
      { return NOX_BOOL_TRUE; }

    size_t index =
      NoxHashTable_get_bucket(t, name);
    if (index == SIZE_MAX) return NOX_BOOL_FALSE;

    // Search for name
    NoxLangObject_variable* last = NULL;
    NoxLangObject_variable* current = t->buckets[index];
    while(current != NULL) { 
      if (strcmp(current->name, name) == 0)
        { break; }

      last = current;
      current = current->next; 
    }
    if (current == NULL)
      // name not found
      { return NOX_BOOL_FALSE; }

    /*
    1. case:
                    ┌──────────┬──────────┬────────┐
    buckets[index]->│   LAST   |  FOUND   |  NULL  |
                    └──────────┴────┬─────┴────────┘
                                  CURRENT
    *->next appoints to the next node.
    If it's NULL, represents the end of
      the bucket.
    But if next is NULL and last is NULL
      too, it represents the start and 
      the end of it.
    */
    if (last == NULL) {
      /*
      First of the bucket
      Updates bucket to next node 
      */
      t->buckets[index] = current->next;
      if (current->next == NULL)
      { // decrease count because it's empty now
        t->count--; }
    }

    /*
    2. case:
                    ┌──────────┬──────────┬────────┐
    buckets[index]->│   LAST   |  FOUND   |  NODE  |
                    └──────────┴────┬─────┴────────┘
                                  CURRENT
    'current'->next it's a node.
    It needs to connects last->next
      to 'NODE' and release found
    If can't, returns false.
    */
    else {
      // Connecting 'last' to 'next'
      last->next = current->next;
    }

    // Now 'current' is NOX_MEM_FREE, it can be
    // released
    NoxLang_free_single(current);

    return NOX_BOOL_TRUE;
}