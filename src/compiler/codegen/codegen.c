static i32 string_id = 0;

static void codegen_expr(FILE *out, ast_node *n, const char *reg) {
  switch (n->type) {
  case AST_CONST:
    fprintf(out, "  mov %s $%lld\n", reg, (long long)n->as.c.value);
    break;
  case AST_STRING:
    i32 id = string_id++;
    fprintf(
        out,
        ".section .rodata\n.L.str%d:\n  .string \"%.*s\"\n.text\n",
        id,
        STRING8_FMT(n->as.str.value)
    );
    fprintf(out, "  lea %s, [rip + .L.str%d]\n", reg, id);
    break;
  case AST_CALL:
    static const char *regs[] = {"rdi", "rsi", "rdx", "rcx", "r8", "r9"};
    i32 i = 0;

    for (ast_node *arg = n->as.call.args; arg; arg = arg->next) {
      if (i >= 6) {
        fprintf(stderr, "codegen: too many arguments\n");
        exit(EXIT_FAILURE);
      }
      codegen_expr(out, arg, regs[i]);
      i++;
    }

    fprintf(out, "  call %.*s@PLT\n", STRING8_FMT(n->as.call.name));
    break;
  default:
    fprintf(stderr, "codegen: unsupported expression\n");
    exit(EXIT_FAILURE);
  }
}

static void codegen_stmt(FILE *out, ast_node *n) {
  if (n->type == AST_EXPR_STMT) {
    codegen_expr(out, n->as.expr_stmt.expr, "rax");
    return;
  }

  fprintf(stderr, "Codegen: unsupported statement\n");
  exit(EXIT_FAILURE);
}

static void codegen_block(FILE *out, ast_node *n) {
  for (ast_node *stmt = n->as.block.stmts; stmt; stmt = stmt->next) {
    codegen_stmt(out, stmt);
  }
}

static void codegen_func(FILE *out, ast_node *n) {
  fprintf(out, ".globl %.*s\n", STRING8_FMT(n->as.func.name));
  fprintf(out, "%.*s:\n", STRING8_FMT(n->as.func.name));
  fprintf(out, "  push rbp\n");
  fprintf(out, "  mov rbp, rsp\n");

  codegen_block(out, n->as.func.body);

  fprintf(out, "  xor eax, eax\n");
  fprintf(out, "  pop rbp\n");
  fprintf(out, "  ret\n");
}

static void codegen(ast_node *prog, FILE *out) {
  fprintf(out, ".intel_syntax noprefix\n");
  fprintf(out, ".text\n");

  for (ast_node *fn = prog->as.prog.funcs; fn; fn = fn->next) {
    codegen_func(out, fn);
  }

  fprintf(out, ".section .note.GNU-stack,\"\",@progbits\n");
}
