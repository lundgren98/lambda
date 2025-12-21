#include "util.h"
#include "lex.h"
#include "ast.h"
#include <stdio.h>

int main() {
	auto ts = lexer("\\x.(\\x.x x) x");
	print_tokens(ts.len, ts.ptr);
	auto const e = ast(ts.len, ts.ptr);
	free_tokens(ts);
	shadow(e);
	print_expr(e);
	free_expr(e);
	printf("\n");
}
