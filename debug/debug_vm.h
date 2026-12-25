#pragma once

#include "../structures/vm_structures.h"

#include "../aux_files/dynamic_array.h"
#include "../aux_files/globals.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Formata um valor da VM em texto compacto.
 * Exemplos: 10, 3.14, true, false, null, none, "abc"
 *
 * @out      - buffer de saída
 * @out_size - tamanho do buffer
 * @value    - valor da VM (pode ser NULL)
 */
static inline void
NoxDebug_vm_value_compact(
  char* out,
  size_t out_size,
  const NoxObject_vm_value* value
) {
  if (out == NULL || out_size == 0)
    { return; }

  if (value == NULL) {
    snprintf(out, out_size, "<null>");
    return;
  }

  switch (value->type) {
    case NOX_INT_VALUE:
      snprintf(out, out_size, "%ld", value->data.integer);
      break;

    case NOX_FLOAT_VALUE:
      snprintf(out, out_size, "%.17g", value->data.floating);
      break;

    case NOX_BOOL_VALUE:
      snprintf(out, out_size, "%s",
        value->data.boolean ? "true" : "false");
      break;

    case NOX_NULL_VALUE:
      snprintf(out, out_size, "null");
      break;

    case NOX_NONE_VALUE:
      snprintf(out, out_size, "none");
      break;

    case NOX_STRING_VALUE:
      if (value->data.string == NULL) {
        snprintf(out, out_size, "\"(null)\"");
      } else {
        snprintf(out, out_size, "\"%s\"", value->data.string);
      }
      break;

    case NOX_INVALID_VALUE:
      snprintf(out, out_size, "<invalid>");
      break;

    default:
      snprintf(out, out_size, "<unknown:%d>", (int)value->type);
      break;
  }
}

/*
 * Monta a stack da VM como texto: [10, 50, null, "abc"]
 * Ordem: base -> topo (índice 0 é o fundo da pilha).
 *
 * Retorna um buffer alocado (malloc) que o chamador deve
 * liberar com free(), ou NULL em caso de falha.
 */
static inline char*
NoxDebug_vm_stack_to_string(
  const NoxObject_dynamic_array* stack
) {
  if (stack == NULL) {
    char* s = (char*)malloc(7);
    if (s != NULL)
      { memcpy(s, "<null>", 7); }
    return s;
  }

  size_t cap = 32;
  size_t len = 0;
  char* buf = (char*)malloc(cap);

  if (buf == NULL)
    { return NULL; }

  buf[len++] = '[';

  for (size_t i = 0; i < stack->count; i++) {
    char item[256];
    const NoxObject_vm_value* v =
      (const NoxObject_vm_value*)NoxDynaArr_get(stack, i);

    NoxDebug_vm_value_compact(item, sizeof(item), v);

    size_t item_len = strlen(item);
    size_t extra = item_len + ((i + 1 < stack->count) ? 2 : 0);

    /* Garante espaço: conteúdo + ", " (opcional) + "]" + '\0' */
    while (len + extra + 2 > cap) {
      size_t new_cap = cap * 2;
      char* grown = (char*)realloc(buf, new_cap);
      if (grown == NULL) {
        free(buf);
        return NULL;
      }
      buf = grown;
      cap = new_cap;
    }

    memcpy(buf + len, item, item_len);
    len += item_len;

    if (i + 1 < stack->count) {
      buf[len++] = ',';
      buf[len++] = ' ';
    }
  }

  buf[len++] = ']';
  buf[len] = '\0';
  return buf;
}

/*
 * Mostra a stack da VM no formato: [10, 50, null, "abc"]
 * Usa NOX_DEBUG_DRAW (aparece com -debug=all ou -debug=draw).
 */
static inline void
NoxDebug_show_vm_stack(const NoxObject_vm_context* ctx) {
  const char* fn = "NoxDebug_show_vm_stack";

  if (ctx == NULL || ctx->stack == NULL) {
    NOX_DEBUG_LOG(NOX_DEBUG_DRAW, "DEBUG", fn,
      "stack: <contexto inválido>\n");
    return;
  }

  char* repr = NoxDebug_vm_stack_to_string(ctx->stack);
  if (repr == NULL) {
    NOX_DEBUG_LOG(NOX_DEBUG_DRAW, "DEBUG", fn,
      "stack: <oom>\n");
    return;
  }

  NOX_DEBUG_LOG(NOX_DEBUG_DRAW, "DEBUG", fn,
    "stack (%zu): %s\n", ctx->stack->count, repr);

  free(repr);
}

/*
 * Visão rápida do contexto da VM (ip + stack).
 * Bom pra chamar entre instruções quando estiver debugando o dispatch.
 */
static inline void
NoxDebug_show_vm(const NoxObject_vm_context* ctx) {
  const char* fn = "NoxDebug_show_vm";

  NOX_DEBUG_LOG(NOX_DEBUG_DRAW, "DEBUG", fn,
    "============= VM STATE =============\n");

  if (ctx == NULL) {
    NOX_DEBUG_LOG(NOX_DEBUG_DRAW, "DEBUG", fn,
      "<contexto inválido>\n");
    NOX_DEBUG_LOG(NOX_DEBUG_DRAW, "DEBUG", fn,
      "====================================\n");
    return;
  }

  {
    char line[128];
    snprintf(line, sizeof(line), "ip: %zu", ctx->ip);
    NOX_DEBUG_LOG(NOX_DEBUG_DRAW, "DEBUG", fn, "%s\n", line);
  }

  if (ctx->bcs != NULL) {
    char line[128];
    snprintf(line, sizeof(line), "bytecode: %zu instr(s)",
      ctx->bcs->count);
    NOX_DEBUG_LOG(NOX_DEBUG_DRAW, "DEBUG", fn, "%s\n", line);
  } else {
    NOX_DEBUG_LOG(NOX_DEBUG_DRAW, "DEBUG", fn,
      "bytecode: <null>\n");
  }

  {
    char* repr = NoxDebug_vm_stack_to_string(ctx->stack);
    if (repr == NULL) {
      NOX_DEBUG_LOG(NOX_DEBUG_DRAW, "DEBUG", fn,
        "stack: <oom>\n");
    } else {
      NOX_DEBUG_LOG(NOX_DEBUG_DRAW, "DEBUG", fn,
        "stack (%zu): %s\n",
        ctx->stack ? ctx->stack->count : 0,
        repr);
      free(repr);
    }
  }

  NOX_DEBUG_LOG(NOX_DEBUG_DRAW, "DEBUG", fn,
    "====================================\n");
}
