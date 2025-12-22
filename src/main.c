#include "util.h"
#include "lex.h"
#include "ast.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Expr * beta_reduce(Expr ** expr, str param, Expr * substitution, bool reduce) {
	auto const e = *expr;
	switch (e->type) {
	case ABS: {
		if (reduce) {
			auto const new = beta_reduce(&e->as.abs.body, e->as.abs.param, substitution, false);
			// free(e->as.abs.param.ptr);
			// free(e);
			print_expr(e);
			printf(" ");
			print_expr(substitution);
			printf(" => ");
			print_expr(new);
			printf("\n");
			return new;
		} else {
			beta_reduce(&e->as.abs.body, param, substitution, reduce);
		}
		break;
	}
	case VAR: {
		if (substitution && e->as.var.len == param.len && !strncmp(e->as.var.ptr, param.ptr, param.len)) {
			//free(e->as.var.ptr);
			//free(e);
			/* hmmmmm... */
			return substitution;
		}
		break;
	}
	case APP: {
		auto new_lhs = beta_reduce(&e->as.app.lhs, param, substitution, false);
		auto const new_rhs = beta_reduce(&e->as.app.rhs, param, substitution, false);
		if (new_lhs->type == ABS) {
			auto const new = beta_reduce(&new_lhs, param, new_rhs, true);
			//if (new != e) free(e);
			*expr = new;
			return new;
		} else {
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
	constexpr int MAX_BUF_SZ = 1024;
	char buf[MAX_BUF_SZ] = {};
	for (;;) {
		printf("$> ");
		fflush(stdout);
		if (!fgets(buf, MAX_BUF_SZ, stdin)) break;
		auto ts = lexer(buf);
		print_tokens(ts.len, ts.ptr);
		auto e = ast(ts.len, ts.ptr);
		free_tokens(ts);
		print_expr(e);
		printf("\n");
		shadow(e);
		print_expr(e);
		printf("\n");
		free_expr(e);
	}
	/*
	print_expr(e);
	printf("\n");
	e = beta_reduce(&e, (str){}, nullptr, false);
	print_expr(e);
	printf("\n");
	*/
}
