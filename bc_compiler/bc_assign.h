#pragma once

#include "../structures/ast_structures.h"
#include "../structures/bc_structures.h"

static inline Nox_BooleanType
NoxBCCompiler_compile_node(const NoxObject_AST_node* n, Nox_BCAccess access);

Nox_BooleanType
NoxBCCompiler_compile_const_instr
(const NoxObject_AST_node* n);

Nox_BooleanType
NoxBCCompiler_compile_expl_instr
(const NoxObject_AST_node* n);


Nox_BooleanType
NoxBCCompiler_compile_declaration
(const NoxObject_AST_node* n);

Nox_BooleanType
NoxBCCompiler_compile_assignment
(const NoxObject_AST_node* n);