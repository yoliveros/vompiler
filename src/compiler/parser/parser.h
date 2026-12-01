#pragma once

#include "../lexer/lexer.h"
#include "ast.h"

ast_node *parse(mem_arena *arena, string8 src);
