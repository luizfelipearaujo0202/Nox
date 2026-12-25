#pragma once

#include "../structures/bc_structures.h"
#include "../structures/ast_structures.h"

NoxObject_bc_loop_context*
NoxBCCompiler_loop_top(void);

Nox_BooleanType
NoxBCCompiler_loop_push(size_t condition_start);

Nox_BooleanType
NoxBCCompiler_loop_pop(void);

Nox_BooleanType
NoxBCCompiler_loop_handle_push(size_t* handle);



Nox_BooleanType
NoxBCCompiler_compile_continue
(const NoxObject_AST_node* n);

Nox_BooleanType
NoxBCCompiler_compile_break
(const NoxObject_AST_node* n);

Nox_BooleanType
NoxBCCompiler_loop_patch_handles(size_t index);