#pragma once

#include "../aux_files/debug.h"

#include "error.h"
#include "../error/error_aux.h"
#include "../error/error_registry.h"
#include "../error/error_structures.h"

#include "../aux_files/globals.h"
#include "../aux_files/dynamic_array.h"
#include "../aux_files/mem_logger.h"

#include "../var/var.h"
#include "../var/var_table.h"
#include "../var/var_scope.h"

#include "../structures/ast_structures.h"
#include "../structures/exec_structures.h"
#include "../structures/structures.h"

#include <math.h>
#include <errno.h>
#include <string.h>
#include <stdarg.h>

#include "../executor/executor_aux.h"
#include "../executor/executor_calc.h"
#include "../executor/executor_vars.h"


static inline Nox_BooleanType
  NoxExec_process_node(
    NoxObject_exec_context* c,
    NoxObject_AST_node* node
  );

static inline Nox_BooleanType
NoxExec_process_statement_array(
  NoxObject_exec_context* c,
  NoxObject_dynamic_array* statements
) {
  if (!NoxExec_context_is_valid(c))
    { return NOX_BOOL_FALSE; }

  if (statements == NULL)
    { return NOX_BOOL_FALSE; }
  if (!NoxDynaArr_is_valid(statements))
    { return NOX_BOOL_FALSE; }

  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "EXECUTOR",
    "process_statement_array",
    "Processing %zu statements\n",
    statements->count
  );

  for (size_t i = 0; i < statements->count; i++) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_TRACE,
      "EXECUTOR",
      "process_statement_array",
      "Statement %zu/%zu\n",
      i + 1, statements->count
    );

    if (c->flow != NOX_FLOW_NONE) break;

    NoxObject_AST_node* node =
      *(NoxObject_AST_node**)NoxDynaArr_get(
        statements, i
      );

    if (node == NULL) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "EXECUTOR",
        "process_statement_array",
        "Statement at index %zu is NULL\n",
        i
      );
      if (!c->diagnostic)
        { return NOX_BOOL_FALSE; }
      continue;
    }

    NOX_DEBUG_LOG(
      NOX_DEBUG_VERIFY,
      "EXECUTOR",
      "process_statement_array",
      "node %zu/%zu = %s\n",
      i + 1, statements->count,
      NoxDebug_show_ast_type(node)
    );

    if (!NoxExec_process_node(c, node)) { 
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "EXECUTOR",
        "process_statement_array",
        "Failed to execute statement at index %zu\n",
        i
      );

      if (!c->diagnostic)
        { return NOX_BOOL_FALSE; }
    }
  }

  return NOX_BOOL_TRUE;
}


static inline Nox_BooleanType
NoxExec_process_while(NoxObject_exec_context* c);

static inline Nox_BooleanType
NoxExec_process_node(
  NoxObject_exec_context *c,
  NoxObject_AST_node *node
) {
  if (!NoxExec_context_is_valid(c))
    { return NOX_BOOL_FALSE; }

  if (node == NULL) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "EXECUTOR",
      "process_node",
      "Cannot process NULL node\n"
    );
    return NOX_BOOL_FALSE;
  }

  c->node = node;

  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "EXECUTOR",
    "process_node",
    "Processing node: %s\n",
    NoxDebug_show_ast_type(node)
  );

  switch (node->type) {
    case NOX_AST_BREAK: {
      c->flow = NOX_FLOW_BREAK;
      return NOX_BOOL_TRUE;
    }

    case NOX_AST_CONTINUE: {
      c->flow = NOX_FLOW_CONTINUE;
      return NOX_BOOL_TRUE;
    }


    case NOX_AST_ASSIGNMENT:
      return NoxExec_write_identifier(c);

    case NOX_AST_BINARY:
      NOX_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "EXECUTOR",
        "process_node",
        "binary op=%s\n",
        NoxDebug_show_ast_operator(node->data.binary.op)
      );
      return
        (NoxExec_calculate(c).status == NOX_CALC_OK)
        ? NOX_BOOL_TRUE
        : NOX_BOOL_FALSE;

    case NOX_AST_BLOCK: {
      NOX_DEBUG_LOG(
        NOX_DEBUG_INFO,
        "EXECUTOR",
        "process_node",
        "criando hashtable local\n"
      );
      /*
      Pega uma tabela da pool (ou cria uma nova já
      com a chave compartilhada do context).
      */
      NoxObject_hash_table* table =
        NoxScopeStack_acquire(c);

      if (table == NULL) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "EXECUTOR",
          "process_node",
          "falha ao criar hashtable local\n"
        );

        return NOX_BOOL_FALSE;
      }

      NOX_DEBUG_LOG(
        NOX_DEBUG_INFO,
        "EXECUTOR",
        "process_node",
        "adicionando hashtable local na stack\n"
      );

      if (!NoxScopeStack_push(
        c,
        table
      )) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "EXECUTOR",
          "process_node",
          "falha ao adicionar hashtable na stack\n"
        );

        NoxHashTable_free(table);
        return NOX_BOOL_FALSE;
      }

      NOX_DEBUG_LOG(
        NOX_DEBUG_INFO,
        "EXECUTOR",
        "process_node",
        "processando array de statements\n"
      );

      Nox_BooleanType ok =
        NoxExec_process_statement_array(
          c, c->node->data.block.statements
        );

        NOX_DEBUG_LOG(
        NOX_DEBUG_INFO,
        "EXECUTOR",
        "process_node",
        "removendo hashtable da stack\n"
      );

      if (!NoxScopeStack_pop(c)) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "EXECUTOR",
          "process_node",
          "falha ao remover hashtable da stack\n"
        );

        // DON'T free hashtable here: main.c already
        // releases it at the final of the program
        return NOX_BOOL_FALSE;
      }

      return ok;
    }

    case NOX_AST_IF: {
      if (node->data.if_statement.condition == NULL)
        { return NOX_BOOL_FALSE; }

      Nox_BooleanType result = 
        NOX_BOOL_FALSE;
      
      if (!NoxExec_eval_condition(
        c,
        node->data.if_statement.condition,
        &result
      )) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_ERROR,
          "EXECUTOR",
          "process_node",
          "condição não pode ser avaliada\n"
        );
        return NOX_BOOL_FALSE;
      }

      NOX_DEBUG_LOG(
        NOX_DEBUG_INFO,
        "EXECUTOR",
        "process_node",
        "criando hashtable local\n"
      );
      /*
      Pega uma tabela da pool (ou cria uma nova já
      com a chave compartilhada do context).
      */
      NoxObject_hash_table* table =
        NoxScopeStack_acquire(c);

      if (table == NULL) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "EXECUTOR",
          "process_node",
          "falha ao criar hashtable local\n"
        );

        return NOX_BOOL_FALSE;
      }

      NOX_DEBUG_LOG(
        NOX_DEBUG_INFO,
        "EXECUTOR",
        "process_node",
        "adicionando hashtable local na stack\n"
      );

      if (!NoxScopeStack_push(
        c,
        table
      )) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "EXECUTOR",
          "process_node",
          "falha ao adicionar hashtable na stack\n"
        );

        NoxHashTable_free(table);
        return NOX_BOOL_FALSE;
      }

      NOX_DEBUG_LOG(
        NOX_DEBUG_VERIFY,
        "EXECUTOR",
        "process_node",
        "condicao=%s -> bool=%d | token=%s\n",
        NoxDebug_show_ast_type(
          node->data.if_statement.condition
        ),
        (int)result,
        NoxDebug_show_token(
          node->data.if_statement.if_token
        )
      );

      Nox_BooleanType ok =
        NOX_BOOL_FALSE;

      if (result) {
        // executa THEN
        ok = NoxExec_process_statement_array(
          c,
          node->data.if_statement.then_branch
        );
      }
      else if (
        node->data.if_statement.else_branch != NULL
      ) {
        // Executa ELSE se existir
        ok = NoxExec_process_statement_array(
          c,
          node->data.if_statement.else_branch
        );
      }
      else {
        // No else branch is a normal no-op, not an execution error.
        ok = NOX_BOOL_TRUE;
      }

      NOX_DEBUG_LOG(
        NOX_DEBUG_INFO,
        "EXECUTOR",
        "process_node",
        "removendo hashtable da stack\n"
      );

      if (!NoxScopeStack_pop(c)) {
        NOX_DEBUG_LOG(
          NOX_DEBUG_FATAL,
          "EXECUTOR",
          "process_node",
          "falha ao remover hashtable da stack\n"
        );

        /*
        Não liberar 'table': o push deu certo, logo
        a stack ainda é dona. O cleanup final resolve.
        */
        return NOX_BOOL_FALSE;
      }

      return ok;
    }

    case NOX_AST_WHILE:
      return NoxExec_process_while(c);

    default: 
      NOX_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "EXECUTOR",
        "process_node",
        "Unknown node: %s",
        NoxDebug_show_ast_type(node)
      );
      return NOX_BOOL_FALSE;
  }
}


static inline Nox_BooleanType
NoxExec_process_while(NoxObject_exec_context* c)
{
  NOX_DEBUG_LOG(NOX_DEBUG_INFO, "EXECUTOR", "process_while", "Iniciado\n");
  if (!NoxExec_context_is_valid(c))
  {
    NOX_DEBUG_LOG(
      NOX_DEBUG_FATAL,
      "EXECUTOR",
      "process_while",
      "contexto inválido\n"
    );
    return NOX_BOOL_FALSE;
  }

  NoxObject_AST_node* node = c->node;
  NoxObject_AST_node* cond = node->data.while_statement.condition;

  while (1) {
    Nox_BooleanType scope_pushed =
      NOX_BOOL_FALSE;

    Nox_BooleanType b =
      NOX_BOOL_FALSE;

    if (!NoxExec_eval_condition(c, cond, &b)) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "EXECUTOR",
        "process_while",
        "eval_condition retornou falso\n"
      );

      return NOX_BOOL_FALSE;
    }

    if (!b) {
      // No scope was pushed yet: popping here would unbalance the stack.
      return NOX_BOOL_TRUE;
    }

    NOX_DEBUG_LOG(
      NOX_DEBUG_INFO,
      "EXECUTOR",
      "process_while",
      "criando hashtable local\n"
    );
    /*
    Pega uma tabela da pool (ou cria uma nova já
    com a chave compartilhada do context).
    */
    NoxObject_hash_table* table =
      NoxScopeStack_acquire(c);

    if (table == NULL) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "EXECUTOR",
        "process_while",
        "falha ao criar hashtable local\n"
      );

      return NOX_BOOL_FALSE;
    }

    NOX_DEBUG_LOG(
      NOX_DEBUG_INFO,
      "EXECUTOR",
      "process_while",
      "adicionando hashtable local na stack\n"
    );

    if (!NoxScopeStack_push(
      c,
      table
    )) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_FATAL,
        "EXECUTOR",
        "process_while",
        "falha ao adicionar hashtable na stack\n"
      );

      NoxHashTable_free(table);
      return NOX_BOOL_FALSE;
    }
    // The stack owns 'table' only after a successful push.
    scope_pushed = NOX_BOOL_TRUE;

    if (!NoxExec_process_statement_array(
      c, node->data.while_statement.body
    )) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "EXECUTOR",
        "process_while",
        "process_statement_array retornou falso\n"
      );

      /*
      Não liberar 'table': o push deu certo e a stack
      ainda é dona. O cleanup final faz o free.
      */
      if (scope_pushed)
        { (void)NoxScopeStack_pop(c); }
      return NOX_BOOL_FALSE;
    }

    Nox_ExecFlow flow = c->flow;
    c->flow = NOX_FLOW_NONE;

    if (scope_pushed)
      { (void)NoxScopeStack_pop(c); }

    if (flow == NOX_FLOW_BREAK) {
      return NOX_BOOL_TRUE;
    }
  }
}


static inline Nox_BooleanType
NoxExec_process_single(NoxObject_exec_context* c, size_t index) 
{
  NOX_DEBUG_LOG(NOX_DEBUG_INFO, "EXECUTOR", "process_single", "Iniciado\n");
  if (!NoxExec_context_is_valid(c))
    { NOX_DEBUG_LOG(NOX_DEBUG_FATAL, "EXECUTOR", "process_single", "Contexto inválido\n");
      return NOX_BOOL_FALSE; }

  NoxObject_AST_node* node = *(NoxObject_AST_node**)\
    NoxDynaArr_get(c->program->statements, index);
  if (node == NULL) {
    NOX_DEBUG_LOG(NOX_DEBUG_FATAL, "EXECUTOR", "process_single", "Nó da AST é NULL\n");
    return NOX_BOOL_FALSE;
  }

  NOX_DEBUG_LOG(
    NOX_DEBUG_VERIFY,
    "EXECUTOR",
    "process_single",
    "index=%zu | node=%s\n",
    index, NoxDebug_show_ast_type(node)
  );

  c->index = index;

  return NoxExec_process_node(c, node);
}



static inline Nox_BooleanType
  NoxExec_process_all(NoxObject_exec_context* c) 
{
  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "EXECUTOR",
    "process_all",
    "Iniciado\n"
  );

  NOX_DEBUG_LOG(
    NOX_DEBUG_INFO,
    "EXECUTOR",
    "process_all",
    "Entrando no loop principal\n"
  );

  while (c->index < c->program->statements->count) {
    NOX_DEBUG_LOG(
      NOX_DEBUG_TRACE,
      "EXECUTOR",
      "process_all",
      "index=%zu/%zu\n",
      c->index, c->program->statements->count
    );
    NOX_DEBUG_LOG(
      NOX_DEBUG_INFO,
      "EXECUTOR",
      "process_all",
      "executando 'process_single'\n"
    );
    if (!NoxExec_process_single(c, c->index)) {
      NOX_DEBUG_LOG(
        NOX_DEBUG_ERROR,
        "EXECUTOR",
        "process_all",
        "'process_single' retornou FALSE\n"
      );
      if (!c->diagnostic)
        { return NOX_BOOL_FALSE; }
    }

    c->index++;
  }

  return NOX_BOOL_TRUE;
}