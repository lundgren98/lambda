#include "util.h"
#include "lex.h"
#include "ast.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Expr * beta_reduce_once(Expr * e, str param, Expr * substitution, bool reduce) {
	switch (e->type) {
	case ABS: {
		if (reduce && substitution) {
			auto const new = beta_reduce_once(e->as.abs.body, e->as.abs.param, substitution, false);
			free(e->name.ptr);
			free(e->as.abs.param.ptr);
			free(e);
			e = new;
		} else {
			beta_reduce_once(e->as.abs.body, param, substitution, reduce);
		}
		break;
	}
	case VAR: {
		if (substitution && e->as.var.len == param.len && !strncmp(e->as.var.ptr, param.ptr, param.len)) {
			free(e->as.var.ptr);
			free(e->name.ptr);
			free(e);
			/* hmmmmm... */
			e = substitution;
		}
		break;
	}
	case APP: {
		if (reduce) {
			auto const new = beta_reduce_once(e->as.app.lhs, param, e->as.app.rhs, reduce);
			free(e->name.ptr);
			free(e);
			e = new;
		} else {
			auto const new_lhs = beta_reduce_once(e->as.app.lhs, param, substitution, reduce);
			auto const new_rhs = beta_reduce_once(e->as.app.rhs, param, substitution, reduce);
			e->as.app.lhs = new_lhs;
			e->as.app.rhs = new_rhs;
		}
		break;
	}
	default: { UNREACHABLE(); break; }
	}
	return e;
}

int main() {
	auto ts = lexer("(\\x.(\\x.x) x) y");
	print_tokens(ts.len, ts.ptr);
	auto e = ast(ts.len, ts.ptr);
	free_tokens(ts);
	shadow(e);
	print_expr(e);
	printf("\n");
	e = beta_reduce_once(e, (str){}, nullptr, true);
	print_expr(e);
	free_expr(e);
	printf("\n");
}
