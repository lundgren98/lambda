#include "lex.h"
#include <stdio.h>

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


