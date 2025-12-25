#include "util.h"
#include "lex.h"
#include "ast.h"
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>

#define RETURN_PRINT(x) do { printf("%s\n", x); return; } while(0)

void try_represent_as_number(Expr * e) {
	if (e->type != ABS) RETURN_PRINT("f not abs!");
	auto const f = e->as.abs.param;
	auto x_body = e->as.abs.body;
	if (x_body->type != ABS) RETURN_PRINT("x for abs");
	auto const x = x_body->as.abs.param;
	Expr * body = x_body->as.abs.body;
	uint64_t count = 0;
	while (body->type == APP) {
		if (body->as.app.lhs->type != VAR) RETURN_PRINT("lhs not var");
		if (!is_eq_str(f, body->as.app.lhs->as.var)) RETURN_PRINT("lhs not f");
		++count;
		body = body->as.app.rhs;
	}
	if (body->type != VAR) RETURN_PRINT("rhs not var");
	if (!is_eq_str(x, body->as.var)) RETURN_PRINT("rhs not x");
	printf("Numeric representation: %lu\n", count);
}


Expr * clone_expr(Expr * e) {
	Expr * new = calloc(1, sizeof(Expr));
	new->type = e->type;
	new->source_location = e->source_location;
	switch (e->type) {
	case VAR: {
		new->as.var = copy_str(&e->as.var);
		break;
	}
	case ABS: {
		new->as.abs.param = copy_str(&e->as.abs.param);
		new->as.abs.body = clone_expr(e->as.abs.body);
		break;
	}
	case APP: {
		new->as.app.lhs = clone_expr(e->as.app.lhs);
		new->as.app.rhs = clone_expr(e->as.app.rhs);
		break;
	};
	default: UNREACHABLE();
	}
	return new;
}


bool beta_reduce_once(Expr * e, str var, Expr * substitute) {
	auto change_happened = false;
	switch (e->type) {
	case VAR: {
		change_happened = (is_eq_str(var, e->as.var));
		if (change_happened) {
			auto const subby = clone_expr(substitute);
			free(e->as.var.ptr);
			// maybe not?
			*e = *subby;
			free(subby);
		}
		break;
	}
	case ABS: {
		change_happened = beta_reduce_once(e->as.abs.body, var, substitute);
		break;
	}
	case APP: {
		auto const lhs_changed = beta_reduce_once(e->as.app.lhs, var, substitute);
		auto const rhs_changed = beta_reduce_once(e->as.app.rhs, var, substitute);
		change_happened = lhs_changed || rhs_changed;
		break;
	};
	default: UNREACHABLE();
	}
	return change_happened;
}

struct pair {
	bool has_changed;
	Expr * e;
};

struct pair eval(Expr * e) {
	auto change_happened = false;
	switch (e->type) {
	case VAR: break;
	case ABS: {
		auto const ret = eval(e->as.abs.body);
		e->as.abs.body = ret.e;
		change_happened = ret.has_changed;
		break;
	}
	case APP: {
		auto const lhs = e->as.app.lhs;
		auto const rhs = e->as.app.rhs;
		if (lhs->type == ABS) {
			beta_reduce_once(lhs->as.abs.body, lhs->as.abs.param, rhs);
			free(e);
			e = lhs->as.abs.body;
			free(lhs->as.abs.param.ptr);
			free(lhs);
			free_expr(rhs);
			change_happened = true;
		} else {
			auto const ret_lhs = eval(lhs);
			auto const ret_rhs = eval(rhs);
			e->as.app.lhs = ret_lhs.e;
			e->as.app.rhs = ret_rhs.e;
			change_happened = ret_lhs.has_changed || ret_rhs.has_changed;
		}
		break;
	};
	default: UNREACHABLE();
	}
	return (struct pair) {
		.has_changed = change_happened,
		.e = e,
	};
}

int main() {
	constexpr int MAX_BUF_SZ = 1024;
	char buf[MAX_BUF_SZ] = {};
	for (;;) {
		printf("$> ");
		fflush(stdout);
		if (!fgets(buf, MAX_BUF_SZ, stdin)) break;

		auto ts = lexer(buf);
		auto e = ast(ts.len, ts.ptr);
		free_tokens(ts);
		shadow(e);

		size_t max_cycles = 100;
		for (size_t cycles = 0;; ++cycles) {
			print_expr(e);
			printf("\n");
			auto const ret = eval(e);
			e = ret.e;
			if (cycles > 0 && !ret.has_changed) {
				print_expr(e);
				printf("\n");
				try_represent_as_number(e);
				break;
			};
			printf("%.2zu: ", cycles);
			if (cycles >= max_cycles) {
				printf("...\n");
				break;
			}
			print_expr(e);
			printf("\n");
			printf("%.2zu: ", cycles);
			shadow(e);
		}
		free_expr(e);
	}
}
