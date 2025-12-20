#include "util.h"
#include "lex.h"
#include "ast.h"
#include <stdio.h>

int main() {
	auto ts = lexer("\\y.(\\x.\\y.x y) x\n");
	print_tokens(ts.len, ts.ptr);
	size_t i = 0;
	auto const e = ast(ts.len, ts.ptr);
	free_tokens(ts);
	shadow(e);
	print_expr(e);
	free_expr(e);
	printf("\n");
}
