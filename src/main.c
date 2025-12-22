#include "util.h"
#include "lex.h"
#include "ast.h"
#include <stdio.h>

int main() {
	constexpr int MAX_BUF_SZ = 1024;
	char buf[MAX_BUF_SZ] = {};
	for (;;) {
		printf("$> ");
		fflush(stdout);
		if (!fgets(buf, MAX_BUF_SZ, stdin)) break;

		auto ts = lexer(buf);
		auto e = ast(ts.len, ts.ptr);
		free_tokens(ts);

		shadow(e);
		printf("shadow: ");
		print_expr(e);
		printf("\n");
		free_expr(e);
	}
}
