#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TODO(x) do { printf("todo: %s", x); exit(EXIT_FAILURE); } while(0)
#define UNREACHABLE() do { printf("unreachable: %s", __func__); exit(EXIT_FAILURE); } while(0)

typedef struct {
	size_t size_of_elem; /* in bytes */
	size_t len;
	size_t cap;
	void * ptr;
} vec;

void free_vec(vec * v, void (* callback)(void *)) {
	for (size_t i = 0; i < v->len; ++i) {
		auto const foo = (void *)&((char *) v->ptr)[i * v->size_of_elem];
		callback(foo);
	}
}

void push(vec * v, void * elem) {
	assert(v->cap != 0);
	if (v->len + 1 > v->cap) {
		v->cap *= 2;
		v->ptr = realloc(v->ptr, v->cap * v->size_of_elem);
	}
	memmove(&((char *) v->ptr)[v->len * v->size_of_elem], elem, v->size_of_elem);
	++v->len;
}

static inline void * get(vec * v, size_t i) {
	assert(v->len > i);
	return &((char *) v->ptr)[i * v->size_of_elem];
}

static inline
void * last(vec * v) {
	return get(v, v->len - 1);
}

static inline
void * pop(vec * v) {
	auto const ret = last(v);
	--v->len;
	return ret;
}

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

[[nodiscard("allocation")]]
str to_str(char const * const s, size_t len) {
	auto const ret = (str) { .len = len, .ptr = calloc(len + 1, sizeof(char)) };
	memcpy(ret.ptr, s, len);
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
			TODO("print_expr APP");
			break;
		}
		default: UNREACHABLE();

	}
	free(e->name.ptr);
	e->name.ptr = nullptr;
	free(e);
}

[[nodiscard("allocation")]]
/* vec of Tokens! */
vec lexer(char const * s) {
	vec tokens = {
		.size_of_elem = sizeof(Token),
		.cap = 16,
	};
	tokens.ptr = calloc(tokens.cap, tokens.size_of_elem);
	for (size_t i = 0; s[i] != '\0'; ++i) switch (s[i]) {
		case '\\': {
			push(&tokens, &(Token){
				.type = BACKSLASH,
				.name = to_str(&s[i], 1)
			});
	        } break;
		case '.': {
			push(&tokens, &(Token){
				.type = DOT,
				.name = to_str(&s[i], 1)
			});
	        } break;
		case ' ':
		case '\t':
		case '\r':
		case '\n': {
			size_t len = 1;
			for (;
			s[i+len] == ' ' ||
			s[i+len] == '\t' ||
			s[i+len] == '\r' ||
			s[i+len] == '\n'
			; ++len);
			push(&tokens, &(Token){
				.type = SPACE,
				.name = to_str(&s[i], len)
			});
	        } break;
		case '\0': { UNREACHABLE(); } break;
		default: {
			push(&tokens, &(Token){
				.type = NAME,
				.name = to_str(&s[i], 1)
			});
	        } break;
	}
	return tokens;
}

void free_token(Token * t) {
	if (t == nullptr) return;
	if (t->name.ptr) {
		free(t->name.ptr);
		t->name.ptr = nullptr;
	}
}

void free_vec_token(void * t) {
	free_token((Token *)t);
	t = nullptr;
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
	auto ts = lexer("\\x.x");
	auto const e = ast(ts.len, ts.ptr, 0);
	print_expr(e);
	free_expr(e);
	free_vec(&ts, free_vec_token);
}
