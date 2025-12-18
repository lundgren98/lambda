#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TODO(x) do { printf("todo: %s", x); exit(EXIT_FAILURE); } while(0)
#define UNREACHABLE() do { printf("unreachable: %s", __func__); exit(EXIT_FAILURE); } while(0)

// VEC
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

// STR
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
str concat_str(str const * s0, str const * s1) {
	auto const ret = (str) { .len = s0->len + s1->len, .ptr = malloc(s0->len + s1->len + 1) };
	memcpy(ret.ptr, s0->ptr, s0->len);
	memcpy(&ret.ptr[s0->len], s1->ptr, s1->len + 1);
	return ret;
}

[[nodiscard("allocation")]]
str to_str(char const * const s, size_t len) {
	auto const ret = (str) { .len = len, .ptr = calloc(len + 1, sizeof(char)) };
	memcpy(ret.ptr, s, len);
	return ret;
}

// --

typedef enum {
	BACKSLASH,
	NAME,
	DOT,
	SPACE,
	LPAREN,
	RPAREN,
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
Expr * ast(size_t const size, Token const tokens[size], size_t * const ii, bool right_assosiative) {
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
		auto const body = ast(size, tokens, &i, true);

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
		expr = ast(size, tokens, &i, true);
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
		auto const rhs = ast(size, tokens, &i, false);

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
		case '(': {
			push(&tokens, &(Token){
				.type = LPAREN,
				.name = to_str(&s[i], 1)
			});
	        } break;
		case ')': {
			push(&tokens, &(Token){
				.type = RPAREN,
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
			; ++len) {};
			//if (s[i+len] != '\0') {
				push(&tokens, &(Token){
					.type = SPACE,
					.name = to_str(&s[i], len)
				});
			//}
			i += len - 1; // -1 since we ++i in the for loop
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

void print_tokens(size_t len, Token tokens[len]) {
	for (size_t i = 0; i < len; ++i) {
		printf("%s", tokens[i].name.ptr);
	}
	printf("\n---\n");
}

Expr * mangle(Expr * e, str param_name, str mangle_name, size_t depth) {
	if (e->type == ABS) {
		assert(depth < (size_t) 99);
		param_name = e->as.abs.param;
		e->as.abs.param.len += 2;
		e->as.abs.param.ptr = malloc(e->as.abs.param.len + 1);
		snprintf(e->as.abs.param.ptr, e->as.abs.param.len + 1, "%s%.2zu", param_name.ptr, depth);
		mangle(e->as.abs.body, param_name, e->as.abs.param, depth+1);
		free(param_name.ptr);
		return e;
	}
	if (e->type == VAR) {
		auto const eqlen = (param_name.len == e->name.len);
		if (eqlen && !strncmp(param_name.ptr, e->name.ptr, e->name.len)) {
			free(e->name.ptr);
			e->name = copy_str(&mangle_name);
		}
		return e;
	}
	if (e->type == APP) {
		mangle(e->as.app.lhs, param_name, mangle_name, depth);
		mangle(e->as.app.rhs, param_name, mangle_name, depth);
		return e;
	}
	UNREACHABLE();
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
	auto ts = lexer("\\x.(\\x.x) x\n");
	print_tokens(ts.len, ts.ptr);
	size_t i = 0;
	auto const e = ast(ts.len, ts.ptr, &i, true);
	auto const pname = (str){};
	auto mname = (str){};
	auto const me = mangle(e, pname, mname, 0);
	print_expr(e);
	printf("\n");
	free_expr(e);
	free_vec(&ts, free_vec_token);
	free(ts.ptr);
}
