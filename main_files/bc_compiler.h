#pragma once

#include "../structures/structures.h"
#include "../structures/bc_structures.h"

static NoxObject_bytecode_context* NOX_BC_CTX = NULL;

#include "../bc_compiler/bc_aux.h"
#include "../bc_compiler/bc_lifetime.h"
#include "../bc_compiler/bc_values.h"
#include "../bc_compiler/bc_expr.h"