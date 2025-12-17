#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TODO(x) do { printf("todo: %s", x); exit(EXIT_FAILURE); } while(0)
#define UNREACHABLE() do { printf("unreachable: %s", __func__); exit(EXIT_FAILURE); } while(0)

typedef struct {
	size_t len;
	char * ptr;
} str;

[[nodiscard("allocation")]]
str copy_str(str const * s) {
	auto const ret = (str) { .len = s->len, .ptr = malloc(s->len + 1) };
	memcpy(ret.ptr, s->ptr, s->len + 1);
	return ret;
}

typedef enum {
	BACKSLASH,
	NAME,
	DOT,
	SPACE,
} Token_type;

typedef struct {
	Token_type type;
	str name;
} Token;

typedef enum {
	VAR,
	ABS,
	APP,
} Expr_type;

typedef struct Expr Expr;
typedef struct { str param; Expr * body; } Abstraction;
typedef struct { Expr * lhs; Expr * rhs; } Application;

struct Expr {
	str name;
	Expr_type type;
	union {
		str var;
		Abstraction abs;
		Application app;
	} as;
};

[[nodiscard("allocation")]]
Expr * ast(size_t const size, Token const tokens[size], size_t const i) {
	assert(size > i);
	auto const tok = tokens[i];
	switch (tok.type) {
	case BACKSLASH: {
		assert(size > i + 3);
		assert(tokens[i+1].type == NAME);

		auto const param = copy_str(&tokens[i+1].name);

		assert(tokens[i+2].type == DOT);
		auto const body = ast(size, tokens, i + 3);

		Expr * a = calloc(1, sizeof(Expr));
		*a = (Expr) {
			.name = copy_str(&tok.name),
			.type = ABS,
			.as.abs = (Abstraction) { .param = param, .body = body },
		};
		return a;
	}
	case NAME: {
		Expr * a = calloc(1, sizeof(Expr));
		*a = (Expr) {
			.type = VAR,
			.name = copy_str(&tok.name),
			.as.var = copy_str(&tok.name),
		};
		return a;
	}
	case DOT:
	case SPACE:
	default: UNREACHABLE(); // WILL LEAK
	}
}

void print_expr(Expr const * e) {
	assert(e != nullptr);
	printf("%s", e->name.ptr);
	switch (e->type) {
		case VAR: break;
		case ABS: {
			printf("%s.", e->as.abs.param.ptr);
			print_expr(e->as.abs.body);
			break;
		}
		case APP: {
			TODO("print_expr APP");
			break;
		}
		default: UNREACHABLE();
	
	}
}

void free_expr(Expr * e) {
	assert(e != nullptr);
	switch (e->type) {
		case VAR: {
			free(e->as.var.ptr);
			break;
		}
		case ABS: {
			free(e->as.abs.param.ptr);
			free_expr(e->as.abs.body);
			break;
		}
		case APP: {
			TODO("print_expr APP");
			break;
		}
		default: UNREACHABLE();
	
	}
	free(e->name.ptr);
	free(e);
}


int main() {
	/* APP {
	 * 	.lhs = ABS {
	 * 		.param = NAME
	 * 		.body = NAME
	 * 	}
	 * 	.rhs = VAR
	 * }
	 */
	Token a[] = {
		{ .type = BACKSLASH, .name = { 1, "\\"} },
		{ .type = NAME, .name = { 1, "x" } },
		{ .type = DOT, .name = { 1, "." } },
		{ .type = NAME, .name = { 1, "x" } },
	};
	auto const e = ast(4, a, 0);
	print_expr(e);
	free_expr(e);
}
