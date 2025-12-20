#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "util.h"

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

struct name_mask {
	/* how many times the orig name has occured at this depth */
	size_t occur;
	str orig;
	str new;
};

constexpr size_t SHADOW_MAX = 99;
constexpr size_t SHADOW_LEN = 2;
void _shadow(Expr * e, vec name_pairs) {
	switch (e->type) {
	case ABS: {
		auto eq = false;
		size_t i = name_pairs.len;
		struct name_mask * np = nullptr;
		for (; i > 0; --i) {
			np = get(&name_pairs, i - 1);
			if (np->orig.len != e->as.abs.param.len) {
				continue;
			}
			if (strncmp(np->orig.ptr, e->as.abs.param.ptr, np->orig.len)) {
				continue;
			}
			eq = true;
			break;
		}
		assert(eq == (bool) i); // annars har jag tänkt krokigt
		auto const depth = eq ? np->occur + 1 : 0;
		assert(depth <= SHADOW_MAX);
		auto const param_name = e->as.abs.param;
		e->as.abs.param.len += SHADOW_LEN;
		e->as.abs.param.ptr = malloc(e->as.abs.param.len + 1);
		snprintf(e->as.abs.param.ptr,
			 e->as.abs.param.len + 1,
			 "%s%.2zu", /* %s%.SHADOW_LENzu */
			 param_name.ptr,
			 depth);
		push(&name_pairs, &(struct name_mask){
			.occur = depth,
			.orig = param_name,
			.new = e->as.abs.param
		}); // worry about performance later, not now...
		_shadow(e->as.abs.body, name_pairs); // copy for all I care
		free(param_name.ptr);
		break;
	}
	case VAR: {
		auto eq = false;
		size_t i = name_pairs.len;
		struct name_mask * np = nullptr;
		for (; i > 0; --i) {
			np = get(&name_pairs, i - 1);
			if (np->orig.len != e->name.len) {
				continue;
			}
			if (strncmp(np->orig.ptr, e->name.ptr, np->orig.len)) {
				continue;
			}
			eq = true;
			break;
		}
		assert(eq == (bool) i); // annars har jag tänkt krokigt
		auto const depth = eq ? np->occur + 1 : 0;
		assert(depth <= SHADOW_MAX);
		if (eq) {
			free(e->name.ptr);
			e->name = copy_str(&np->new);
		}
		break;
	}
	case APP: {
		_shadow(e->as.app.lhs, name_pairs);
		_shadow(e->as.app.rhs, name_pairs);
		break;
	}
	default: { UNREACHABLE(); break; }
	}
}

void shadow(Expr * e) {
	auto name_pairs = (vec){
		.size_of_elem = sizeof(struct name_mask),
		.cap = 16,
	};
	name_pairs.ptr = malloc(name_pairs.cap * name_pairs.size_of_elem);
	_shadow(e, name_pairs);
	free(name_pairs.ptr);
}
