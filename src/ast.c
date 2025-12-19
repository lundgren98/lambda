#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "ast.h"

void print_expr(Expr const * e) {
	assert(e != nullptr);
	printf("(");
	switch (e->type) {
		case VAR: {
			printf("%s", e->name.ptr);
			break;
		}
		case ABS: {
			printf("%s", e->name.ptr);
			printf("%s.", e->as.abs.param.ptr);
			print_expr(e->as.abs.body);
			break;
		}
		case APP: {
			print_expr(e->as.app.lhs);
			printf(" ");
			print_expr(e->as.app.rhs);
			break;
		}
		default: UNREACHABLE();

	}
	printf(")");
}

void free_expr(Expr * e) {
	assert(e != nullptr);
	switch (e->type) {
		case VAR: {
			free(e->as.var.ptr);
			e->as.var.ptr = nullptr;
			break;
		}
		case ABS: {
			free(e->as.abs.param.ptr);
			e->as.var.ptr = nullptr;
			free_expr(e->as.abs.body);
			e->as.abs.body = nullptr;
			break;
		}
		case APP: {
			free_expr(e->as.app.lhs);
			e->as.app.lhs = nullptr;
			free_expr(e->as.app.rhs);
			e->as.app.rhs = nullptr;
			break;
		}
		default: UNREACHABLE();

	}
	free(e->name.ptr);
	e->name.ptr = nullptr;
	free(e);
}

[[nodiscard("allocation")]]
Expr * _ast(size_t const size, Token const tokens[size], size_t * const ii, bool right_assosiative) {
	size_t i = *ii;
	assert(size > i);
	auto const tok = tokens[i];
	Expr * expr = nullptr;
	switch (tok.type) {
	case BACKSLASH: {
		assert(size > i + 3);
		assert(tokens[i+1].type == NAME);

		auto const param = copy_str(&tokens[i+1].name);

		assert(tokens[i+2].type == DOT);

		i = i+3;
		auto const body = _ast(size, tokens, &i, true);

		expr = calloc(1, sizeof(Expr));
		*expr = (Expr) {
			.name = copy_str(&tok.name),
			.type = ABS,
			.as.abs = (Abstraction) { .param = param, .body = body },
		};
		break;
	}
	case NAME: {
		i = i + 1;
		expr = calloc(1, sizeof(Expr));
		*expr = (Expr) {
			.type = VAR,
			.name = copy_str(&tok.name),
			.as.var = copy_str(&tok.name),
		};
		break;
	}
	case LPAREN: {
		assert(size > i + 2);
		++i;
		expr = _ast(size, tokens, &i, true);
		assert(tokens[i].type == RPAREN);
		++i;
		break;
	}
	case SPACE:
	case DOT:
	default: UNREACHABLE(); // WILL LEAK
	}
	assert(*ii != i);
	while (right_assosiative && i+1 < size && tokens[i].type == SPACE) {
		i = i + 1;
		auto const lhs = expr;
		auto const rhs = _ast(size, tokens, &i, false);

		expr = calloc(1, sizeof(Expr));
		*expr = (Expr) {
			.name = {},
			.type = APP,
			.as.app = (Application) { .lhs = lhs, .rhs = rhs },
		};
	}
	*ii = i;
	return expr;
}

[[nodiscard("allocation")]]
Expr * ast(size_t const size, Token const tokens[size]) {
	size_t i = 0;
	return _ast(size, tokens, &i, true);
}


constexpr size_t SHADOW_MAX = 99;
constexpr size_t SHADOW_LEN = 2;
void _shadow(Expr * e, str param_name, str new_param_name, size_t depth) {
	switch (e->type) {
	case ABS: {
		assert(depth <= SHADOW_MAX);
		param_name = e->as.abs.param;
		e->as.abs.param.len += SHADOW_LEN;
		e->as.abs.param.ptr = malloc(e->as.abs.param.len + 1);
		snprintf(e->as.abs.param.ptr,
			 e->as.abs.param.len + 1,
			 "%s%.2zu", /* %s%.SHADOW_LENzu */
			 param_name.ptr,
			 depth);
		_shadow(e->as.abs.body, param_name, e->as.abs.param, depth+1);
		free(param_name.ptr);
		break;
	}
	case VAR: {
		auto const eqlen = (param_name.len == e->name.len);
		if (eqlen && !strncmp(param_name.ptr, e->name.ptr, e->name.len)) {
			free(e->name.ptr);
			e->name = copy_str(&new_param_name);
		}
		break;
	}
	case APP: {
		_shadow(e->as.app.lhs, param_name, new_param_name, depth);
		_shadow(e->as.app.rhs, param_name, new_param_name, depth);
		break;
	}
	default: { UNREACHABLE(); break; }
	}
}

void shadow(Expr * e) {
	_shadow(e, (str){}, (str){}, 0);
}
