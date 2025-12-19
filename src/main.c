#include "util.h"
#include "lex.h"
#include "ast.h"
#include <stdio.h>

int main() {
	auto ts = lexer("\\x.(\\x.x) x\n");
	print_tokens(ts.len, ts.ptr);
	size_t i = 0;
	auto const e = ast(ts.len, ts.ptr, &i, true);
	free_vec(&ts, free_vec_token);
	free(ts.ptr);
	shadow(e, (str){}, (str){}, 0);
	print_expr(e);
	free_expr(e);
	printf("\n");
}
