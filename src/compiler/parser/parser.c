#include "parser.h"
#include "base/base_arena.h"
#include "compiler/lexer/lexer.h"
#include "compiler/parser/ast.h"

typedef struct {
  lexer lx;
  token *cur;
  mem_arena *arena;
} parser;

static void advance(parser *p) { p->cur = lexer_next_token(&p->lx); }

static void error(parser *p, const char *expected) {
  fprintf(
      stderr,
      "parse error at %d:%d: expected %s\n",
      p->cur->line,
      p->cur->column,
      expected
  );

  exit(EXIT_FAILURE);
}

static b32 match(parser *p, token_type type) {
  if (p->cur->type != type)
    return false;

  advance(p);
  return true;
}

static token *expected(parser *p, token_type type, const char *what) {
  if (p->cur->type != type)
    error(p, what);

  token *t = p->cur;
  advance(p);
  return t;
}

static ast_node *new_node(parser *p, ast_node_type type) {
  ast_node *n = PUSH_STRUCT(p->arena, ast_node);
  n->type = type;
  return n;
}

static ast_node *parse_expr(parser *p) {
  if (p->cur->type == TOK_STRING) {
    token *t = p->cur;
    advance(p);

    ast_node *n = new_node(p, AST_STRING);
    n->as.str.value = t->lexeme;
    return n;
  }

  if (p->cur->type == TOK_IDENT) {
    token *name = p->cur;
    advance(p);

    expected(p, TOK_LPAREN, "'('");

    ast_node *call = new_node(p, AST_CALL);
    call->as.call.name = name->lexeme;

    ast_node **tail = &call->as.call.args;
    if (p->cur->type != TOK_RPAREN) {
      do {
        ast_node *arg = parse_expr(p);
        *tail = arg;
        tail = &arg->next;
      } while (match(p, TOK_COMMA));
    }

    expected(p, TOK_RPAREN, "')'");
    return call;
  }

  error(p, "expression");
  return nullptr;
}

static ast_node *parse_stmt(parser *p) {
  ast_node *expr = parse_expr(p);
  expected(p, TOK_SEMI, "';'");

  ast_node *n = new_node(p, AST_EXPR_STMT);
  n->as.expr_stmt.expr = expr;
  return n;
}

static ast_node *parse_block(parser *p) {
  expected(p, TOK_LBRACE, "'{'");
  ast_node *block = new_node(p, AST_BLOCK);
  ast_node **tail = &block->as.block.stmts;

  while (p->cur->type != TOK_RBRACE && p->cur->type != TOK_EOF) {
    ast_node *stmt = parse_stmt(p);
    *tail = stmt;
    tail = &stmt->next;
  }

  expected(p, TOK_RBRACE, "'}'");
  return block;
}

static ast_node *parse_func(parser *p) {
  if (p->cur->type != TOK_KEYWORD)
    error(p, "type");

  keyword_type ret = p->cur->extra.keyword;
  advance(p);

  token *name = expected(p, TOK_IDENT, "function name");
  expected(p, TOK_LPAREN, "'('");
  expected(p, TOK_RPAREN, "')'");

  ast_node *body = parse_block(p);

  ast_node *fn = new_node(p, AST_FUNC);
  fn->as.func.ret_type = ret;
  fn->as.func.name = name->lexeme;
  fn->as.func.body = body;

  return fn;
}

ast_node *parse(mem_arena *arena, string8 src) {
  parser p = {0};
  p.arena = arena;

  lexer_init(arena, &p.lx, src);
  advance(&p);

  ast_node *prog = new_node(&p, AST_PROGRAM);
  ast_node **tail = &prog->as.prog.funcs;

  while (p.cur->type != TOK_EOF) {
    ast_node *fn = parse_func(&p);
    *tail = fn;
    tail = &fn->next;
  }

  return prog;
}
