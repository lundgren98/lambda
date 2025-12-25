#ifndef LEX_H
#define LEX_H
#include "util.h"

typedef enum {
	BACKSLASH,
	NAME,
	DOT,
	SPACE,
	LPAREN,
	RPAREN,
} Token_type;

typedef struct {
	size_t source_location;
	Token_type type;
	str name;
} Token;

[[nodiscard("allocation")]]
/* vec of Tokens! */
vec lexer(char const * s, size_t size);
void print_tokens(size_t len, Token tokens[len]);
void free_tokens(vec);

#endif
