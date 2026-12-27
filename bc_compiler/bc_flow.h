#pragma once

#include "../structures/bc_structures.h"
#include "../structures/ast_structures.h"

NoxObject_bc_jump_context*
NoxBCCompiler_jump_top(void);

Nox_BooleanType
NoxBCCompiler_jump_push(size_t condition_start);

Nox_BooleanType
NoxBCCompiler_jump_pop(void);

Nox_BooleanType
NoxBCCompiler_jump_handle_push
(NoxObject_bc_jump* jmp);

Nox_BooleanType
NoxBCCompiler_jump_patch_handles
(size_t index, Nox_BC_JumpType type);



Nox_BooleanType
NoxBCCompiler_compile_continue
(const NoxObject_AST_node* n);

Nox_BooleanType
NoxBCCompiler_compile_break
(const NoxObject_AST_node* n);