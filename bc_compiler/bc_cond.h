#pragma once

#include "../structures/ast_structures.h"
#include "../structures/bc_structures.h"

Nox_BooleanType
NoxBCCompiler_compile_if_statement
(const NoxObject_AST_node* n);

Nox_BooleanType
NoxBCCompiler_compile_for_statement
(const NoxObject_AST_node* n);

Nox_BooleanType
NoxBCCompiler_compile_while_statement
(const NoxObject_AST_node* n);