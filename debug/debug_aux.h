#pragma once

#include "../aux_files/globals.h"
#include <stdio.h>

/*
 * DEBUG TREE HELPERS
 */

static inline void
NoxDebug_tree_line(
  const char* caller,
  const char* prefix,
  const char* branch,
  const char* content
) {
  NOX_DEBUG_LOG(
    NOX_DEBUG_DRAW,
    "DEBUG",
    caller,
    "%s%s%s\n",
    prefix,
    branch,
    content
  );
}