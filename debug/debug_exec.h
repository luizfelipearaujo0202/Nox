#pragma once

#include "debug_aux.h"
#include "../structures/exec_structures.h"

static inline const char* 
  NoxDebug_show_calc_status(const Nox_CalcStatus s)
  {
  switch (s) {
    case NOX_CALC_OK: return "CALC_OK";
    case NOX_CALC_INVALID_ACCESS:     return "CALC_INVALID_ACCESS";
    case NOX_CALC_INVALID_AST_TYPE:   return "CALC_INVALID_AST_TYPE";
    case NOX_CALC_INVALID_EXPRESSION: return "CALC_INVALID_EXPRESSION";
    case NOX_CALC_OUT_OF_MEMORY:      return "CALC_OUT_OF_MEMORY";
    case NOX_CALC_A_NOT_NUMBER:       return "CALC_A_NOT_NUMBER";
    case NOX_CALC_B_NOT_NUMBER:       return "CALC_B_NOT_NUMBER";
    case NOX_CALC_DIVISION_BY_ZERO:   return "CALC_DIVISION_BY_ZERO";
    default: return "UNKNOWN_CALC_STATUS";
  }
}

static inline const char*
NoxDebug_value_type_name(Nox_ValueType type) {
  switch (type) {
    case NOX_NONE_VALUE:   return "NONE";
    case NOX_NULL_VALUE:   return "NULL";
    case NOX_INT_VALUE:    return "INT";
    case NOX_FLOAT_VALUE:  return "FLOAT";
    case NOX_STRING_VALUE: return "STR";
    case NOX_BOOL_VALUE:   return "BOOL";
    case NOX_INVALID_VALUE:return "INVALID";
    default:           return "UNKNOWN";
  }
}

static inline const char*
NoxDebug_value_type_name_lower(Nox_ValueType type) {
  switch (type) {
    case NOX_NONE_VALUE:   return "none";
    case NOX_NULL_VALUE:   return "null";
    case NOX_INT_VALUE:    return "int";
    case NOX_FLOAT_VALUE:  return "float";
    case NOX_STRING_VALUE: return "str";
    case NOX_BOOL_VALUE:   return "bool";
    case NOX_INVALID_VALUE:return "invalid";
    default:           return "unknown";
  }
}

/*
 * VARIABLE
 */

static inline void
NoxDebug_show_var_internal(
  const char* caller,
  const char* prefix,
  const char* branch,
  const NoxLangObject_variable* var
) {
  char buffer[256];

  NoxDebug_tree_line(
    caller, prefix, branch, "Variável"
  );

  if (var == NULL) {
    NoxDebug_tree_line(
      caller, prefix, "    ", "NULL"
    );
    return;
  }

  snprintf(
    buffer, sizeof(buffer),
    "Nome: \"%s\"",
    var->name ? var->name : "(null)"
  );

  NoxDebug_tree_line(
    caller, prefix, "    ├── ", "Identificador"
  );

  NoxDebug_tree_line(
    caller, prefix, "    │   ├── ", buffer
  );

  snprintf(
    buffer, sizeof(buffer),
    "Endereço: %p",
    (void*)var
  );

  NoxDebug_tree_line(
    caller, prefix, "    │   ├── ", buffer
  );

  snprintf(
    buffer, sizeof(buffer),
    "Ponteiro do nome: %p",
    (void*)var->name
  );

  NoxDebug_tree_line(
    caller, prefix, "    │   └── ", buffer
  );

  NoxDebug_tree_line(
    caller, prefix, "    ├── ", "Configuração"
  );

  snprintf(
    buffer, sizeof(buffer),
    "Tipo explícito: %s",
    var->explicit_type
        ? "TRUE"
        : "FALSE"
  );

  if (!var->explicit_type) {
    NoxDebug_tree_line(
      caller, prefix, "    │   └── ", buffer
    );
  } else {
    NoxDebug_tree_line(
      caller, prefix, "    │   ├── ", buffer
    );

    snprintf(
      buffer, sizeof(buffer),
      "Tipo declarado: %s",
      NoxDebug_value_type_name(var->declared_type)
    );

    NoxDebug_tree_line(
      caller, prefix, "    │   └── ", buffer
    );
  }

  NoxDebug_tree_line(
    caller, prefix, "    └── ", "Valor"
  );

  if (var->value == NULL) {
    NoxDebug_tree_line(
        caller, prefix, "        └── ",
        "Valor: NULL"
    );
    return;
  }

  snprintf(
    buffer, sizeof(buffer),
    "Endereço: %p",
    (void*)var->value
  );

  NoxDebug_tree_line(
    caller, prefix, "        ├── ", "Estrutura"
  );

  NoxDebug_tree_line(
    caller, prefix, "        │   └── ",
      buffer
  );

  snprintf(
    buffer, sizeof(buffer),
    "Ref count: %zu",
    var->value->ref_count
  );

  NoxDebug_tree_line(
    caller, prefix, "        ├── ", buffer
  );

  NoxDebug_tree_line(
    caller, prefix, "        ├── ", "Tipo"
  );

  snprintf(
    buffer, sizeof(buffer),
    "Tipo geral: %s",
    NoxDebug_value_type_name(var->value->type)
  );

  NoxDebug_tree_line(
    caller, prefix, "        │   └── ", buffer
  );

  NoxDebug_tree_line(
    caller, prefix, "        └── ", "Conteúdo"
  );

  switch (var->value->type) {
    case NOX_INT_VALUE:
        snprintf(
            buffer, sizeof(buffer),
            "Valor: %ld",
            var->value->data.v_int
        );
        break;

    case NOX_FLOAT_VALUE:
        snprintf(
            buffer, sizeof(buffer),
            "Valor: %.17g",
            var->value->data.v_float
        );
        break;

    case NOX_STRING_VALUE:
        snprintf(
            buffer, sizeof(buffer),
            "Valor: %s",
            var->value->data.v_string
                ? var->value->data.v_string
                : "(null)"
        );
        break;

    case NOX_BOOL_VALUE:
        snprintf(
            buffer, sizeof(buffer),
            "Valor: %s",
            var->value->data.v_bool
                ? "TRUE"
                : "FALSE"
        );
        break;

    case NOX_NONE_VALUE:
        snprintf(buffer, sizeof(buffer), "Valor: NONE");
        break;

    case NOX_NULL_VALUE:
        snprintf(buffer, sizeof(buffer), "Valor: NULL");
        break;

    case NOX_INVALID_VALUE:
        snprintf(buffer, sizeof(buffer), "Valor: INVALID");
        break;

    default:
        snprintf(buffer, sizeof(buffer), "Valor: UNKNOWN");
        break;
  }

  NoxDebug_tree_line(
      caller, prefix, "            └── ", buffer
  );
}

static inline void
NoxDebug_show_var(const NoxLangObject_variable* var) {
  NoxDebug_show_var_internal(
      __func__, "", "", var
  );
}

/*
 * HASH TABLE
 */

static inline void
NoxDebug_show_table(
    const NoxObject_hash_table* table
) {
  char buffer[256];

  const char* caller = __func__;

  NoxDebug_tree_line(
      caller, "", "", "Hash Table"
  );

  if (table == NULL) {
    NoxDebug_tree_line(
        caller, "", "└── ", "NULL"
    );
    return;
  }

  snprintf(
      buffer, sizeof(buffer),
      "Endereço: %p",
      (void*)table
  );

  NoxDebug_tree_line(
      caller, "", "├── ", buffer
  );

  snprintf(
      buffer, sizeof(buffer),
      "Capacidade: %zu",
      table->capacity
  );

  NoxDebug_tree_line(
      caller, "", "├── ", buffer
  );

  snprintf(
      buffer, sizeof(buffer),
      "Elementos: %zu",
      table->count
  );

  NoxDebug_tree_line(
      caller, "", "├── ", buffer
  );

  snprintf(
      buffer, sizeof(buffer),
      "Tamanho inicial do bucket: %zu",
      table->bucket_size
  );

  NoxDebug_tree_line(
      caller, "", "├── ", buffer
  );

  snprintf(
      buffer, sizeof(buffer),
      "Limite por bucket: %zu",
      table->max_bucket_size
  );

  NoxDebug_tree_line(
      caller, "", "└── ", "Buckets"
  );

  if (table->buckets == NULL) {
    NoxDebug_tree_line(
        caller, "", "    └── ", "NULL"
    );
    return;
  }

  for (size_t i = 0; i < table->capacity; i++) {
    const NoxLangObject_variable* current = table->buckets[i];

    snprintf(
        buffer, sizeof(buffer),
        "[%zu]",
        i
    );

    NoxDebug_tree_line(
        caller, "    ",
        i == table->capacity - 1
            ? "└── "
            : "├── ",
        buffer
    );

    if (current == NULL) {
      NoxDebug_tree_line(
          caller, "    ",
          i == table->capacity - 1
              ? "    "
              : "│   ",
          "EMPTY"
      );
      continue;
    }

    size_t chain_index = 0;

    while (current != NULL) {
      snprintf(
          buffer, sizeof(buffer),
          "Node %zu: \"%s\" | %p",
          chain_index,
          current->name ? current->name : "(null)",
          (void*)current
      );

      NoxDebug_tree_line(
          caller, "    ",
          current->next ? "│   ├── " : "│   └── ",
          buffer
      );

      current = current->next;
      chain_index++;
    }
  }
}