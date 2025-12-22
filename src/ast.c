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
			printf("%s", e->as.var.ptr);
			break;
		}
		case ABS: {
			printf("\\");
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
	free(e);
}

[[nodiscard("allocation")]]
static
Expr * _ast(size_t const size, Token const tokens[size], size_t * const ii, bool right_assosiative) {
	size_t i = *ii;
	assert(size > i);
	auto const tok = tokens[i];
	Expr * expr = nullptr;
	switch (tok.type) {
	case BACKSLASH: {
		vec params = {
			.size_of_elem = sizeof(str),
			.cap = 1,
			.ptr = malloc(sizeof(str))
		};
		assert(size > i + 3);
		++i;
		for (; tokens[i+1].type == SPACE; i += 2) {
			assert(size > i + 2);
			auto const name_token = tokens[i];
			assert(name_token.type == NAME);
			printf("\"%s\"\n", name_token.name.ptr);
			auto const dot_or_space_token = tokens[i+1];
			assert(tokens[i+1].type == DOT || tokens[i+1].type == SPACE);
			auto const param = copy_str(&tokens[i].name);
			push(&params, &param);
		}
		assert(tokens[i+1].type == DOT);
		auto const param = copy_str(&tokens[i].name);
		push(&params, &param);

		auto body = _ast(size, tokens, &i, true);
		while (params.len > 0) {
			auto const param = *(str *) pop(&params);
			expr = calloc(1, sizeof(Expr));
			*expr = (Expr) {
				.source_location = tokens[*ii].source_location,
				.type = ABS,
				.as.abs = (Abstraction) { .param = param, .body = body },
			};
			body = expr;
		}
		free(params.ptr);
		break;
	}
	case NAME: {
		expr = calloc(1, sizeof(Expr));
		*expr = (Expr) {
			.source_location = tokens[*ii].source_location,
			.type = VAR,
			.as.var = copy_str(&tok.name),
		};
		++i;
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
		++i;
		auto const lhs = expr;
		auto const rhs = _ast(size, tokens, &i, false);
		expr = calloc(1, sizeof(Expr));
		*expr = (Expr) {
			.source_location = expr->source_location,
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

/* Returns nullptr if there was no match */
struct name_mask * get_matching_mask(str const * const s, vec const * const name_pairs) {
	auto eq = false;
	struct name_mask * np = nullptr;
	for (size_t i = name_pairs->len; i > 0; --i) {
		np = get(name_pairs, i - 1);
		eq = np->orig.len == s->len &&
			!strncmp(np->orig.ptr, s->ptr, s->len);
		if (eq) return np;
	}
	return nullptr;
}

constexpr size_t SHADOW_MAX = 999;
constexpr size_t SHADOW_LEN = 3;
void _shadow(Expr * e, vec name_pairs) {
	switch (e->type) {
	case ABS: {
		auto const param_name = e->as.abs.param;
		auto const np = get_matching_mask(&param_name, &name_pairs);
		auto const occur = (np) ? np->occur + 1 : 0;
		assert(e->source_location <= SHADOW_MAX);
		e->as.abs.param.len += SHADOW_LEN;
		e->as.abs.param.ptr = malloc(e->as.abs.param.len + 1);
		snprintf(e->as.abs.param.ptr,
			 e->as.abs.param.len + 1,
			 "%s%.3zu", /* %s%.SHADOW_LENzu */
			 param_name.ptr,
			 e->source_location);
		push(&name_pairs, &(struct name_mask){
			.occur = e->source_location,
			.orig = param_name,
			.new = e->as.abs.param
		}); // worry about performance later, not now...
		_shadow(e->as.abs.body, name_pairs); // copy for all I care
		free(param_name.ptr);
		break;
	}
	case VAR: {
		auto const np = get_matching_mask(&e->as.var, &name_pairs);
		if (np) {
			free(e->as.var.ptr);
			e->as.var = copy_str(&np->new);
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
