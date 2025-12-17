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

Expr * ast(size_t const size, Token const tokens[size], size_t const index) {
	assert(size > index);
	auto const tok = tokens[index];
	if (tok.type == BACKSLASH) {
		assert(size > index + 3);
		assert(tokens[index+1].type == NAME);

		auto const nameref = tokens[index+1].name;
		auto const param = (str) { .len = nameref.len, .ptr = malloc(nameref.len + 1) };
		memcpy(param.ptr, nameref.ptr, nameref.len + 1);

		assert(tokens[index+2].type == DOT);
		auto const body = ast(size, tokens, index + 3);

		Expr * a = calloc(1, sizeof(Expr));

		auto const toknameref = tok.name;
		a->name = (str) { .len = toknameref.len, .ptr = malloc(nameref.len + 1)  };
		memcpy(a->name.ptr, toknameref.ptr, toknameref.len + 1);
		a->type = ABS;
		a->as.abs = (Abstraction) { .param = param, .body = body };
		return a;
	}
	if (tok.type == NAME) {
		Expr * a = calloc(1, sizeof(Expr));
		a->type = VAR;

		auto const toknameref = tok.name;
		a->name = (str) { .len = toknameref.len, .ptr = calloc(toknameref.len + 1, sizeof(char))  };
		memcpy(a->name.ptr, toknameref.ptr, toknameref.len);
		a->as.var = (str) { .len = toknameref.len, .ptr = calloc(toknameref.len + 1, sizeof(char))  };
		memcpy(a->as.var.ptr, toknameref.ptr, toknameref.len);
		return a;
	}
	UNREACHABLE(); // WILL LEAK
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
