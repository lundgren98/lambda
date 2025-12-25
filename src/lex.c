#include "lex.h"
#include "util.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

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

void free_tokens(vec ts) {
	free_vec(&ts, free_vec_token);
	free(ts.ptr);
}

void print_tokens(size_t len, Token tokens[len]) {
	for (size_t i = 0; i < len; ++i) {
		printf("%s", tokens[i].name.ptr);
	}
	printf("\n---\n");
}

static inline
bool c_is_legal(char c) {
	return (c > ' ' &&
		c != '.' &&
		c != '(' &&
		c != ')' &&
		c != '\\');
}

static inline
bool c_is_beg_legal(char c) {
	return (!('0' <= c && c <= '9') && c_is_legal(c));
}

[[nodiscard("allocation")]]
vec number_as_token(uint64_t num, size_t source_location) {
	vec tokens = {
		.size_of_elem = sizeof(Token),
		.cap = 16,
	};
	tokens.ptr = calloc(tokens.cap, tokens.size_of_elem);
	push(&tokens, &(Token){
		.source_location = source_location,
		.type = LPAREN,
		.name = to_str("(", 1)
	});
	push(&tokens, &(Token){
		.source_location = source_location,
		.type = BACKSLASH,
		.name = to_str("\\", 1)
	});
	push(&tokens, &(Token){
		.source_location = source_location,
		.type = NAME,
		.name = to_str("f", 1)
	});
	push(&tokens, &(Token){
		.source_location = source_location,
		.type = DOT,
		.name = to_str(".", 1)
	});
	push(&tokens, &(Token){
		.source_location = source_location,
		.type = BACKSLASH,
		.name = to_str("\\", 1)
	});
	push(&tokens, &(Token){
		.source_location = source_location,
		.type = NAME,
		.name = to_str("x", 1)
	});
	push(&tokens, &(Token){
		.source_location = source_location,
		.type = DOT,
		.name = to_str(".", 1)
	});
	for (uint64_t i = 0; i < num; ++i) {
		push(&tokens, &(Token){
			.source_location = source_location,
			.type = LPAREN,
			.name = to_str("(", 1)
		});
		push(&tokens, &(Token){
			.source_location = source_location,
			.type = NAME,
			.name = to_str("f", 1)
		});
		push(&tokens, &(Token){
			.source_location = source_location,
			.type = SPACE,
			.name = to_str(" ", 1)
		});
	}
	push(&tokens, &(Token){
		.source_location = source_location,
		.type = NAME,
		.name = to_str("x", 1)
	});
	for (uint64_t i = 0; i < num; ++i) {
		push(&tokens, &(Token){
			.source_location = source_location,
			.type = RPAREN,
			.name = to_str(")", 1)
		});
	}
	push(&tokens, &(Token){
		.source_location = source_location,
		.type = RPAREN,
		.name = to_str(")", 1)
	});
	return tokens;
}

[[nodiscard("allocation")]]
/* vec of Tokens! */
vec lexer(char const * s, size_t size) {
	vec tokens = {
		.size_of_elem = sizeof(Token),
		.cap = 16,
	};
	tokens.ptr = calloc(tokens.cap, tokens.size_of_elem);
	for (size_t i = 0; i < size && s[i] != '\0'; ++i) switch (s[i]) {
		case '\\': {
			push(&tokens, &(Token){
				.source_location = i,
				.type = BACKSLASH,
				.name = to_str(&s[i], 1)
			});
	        } break;
		case '.': {
			push(&tokens, &(Token){
				.source_location = i,
				.type = DOT,
				.name = to_str(&s[i], 1)
			});
	        } break;
		case '(': {
			push(&tokens, &(Token){
				.source_location = i,
				.type = LPAREN,
				.name = to_str(&s[i], 1)
			});
	        } break;
		case ')': {
			push(&tokens, &(Token){
				.source_location = i,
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
					.source_location = i,
					.type = SPACE,
					.name = to_str(&s[i], len)
				});
			//}
			i += len - 1; // -1 since we ++i in the for loop
	        } break;
		case '\0': { UNREACHABLE(); } break;
		default: {
			if ('0' <= s[i] && s[i] <= '9') {
				uint64_t acc = 0;
				auto const ii = i;
				for (;'0' <= s[i] && s[i] <= '9'; ++i) {
					acc = acc * 10 + s[i] - '0';
				}
				auto const num = number_as_token(acc, ii);
				for (size_t n = 0; n < num.len; ++n) {
					Token * t = get(&num, n);
					push(&tokens, t);
				}
				Token * t = get(&num, 0);
				free(t);
				--i;
				break;
			}
			if (!c_is_beg_legal(s[i])) {
				printf("illegal: %d a.k.a \"%c\"", s[i], s[i]);
				UNREACHABLE();
				break;
			}
			size_t len = 1;
			while (c_is_legal(s[i+len])) ++len;
			push(&tokens, &(Token){
				.source_location = i,
				.type = NAME,
				.name = to_str(&s[i], len)
			});
			i += len - 1; // -1 since we ++i in the for loop
	        } break;
	}
	return tokens;
}
