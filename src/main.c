#include "util.h"
#include "lex.h"
#include "ast.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

#define ERROR -1

bool beta_reduce_once(Expr * e, str var, Expr * substitute) {
	auto change_happened = false;
	switch (e->type) {
	case VAR: {
		change_happened = (is_eq_str(var, e->as.var));
		if (change_happened) {
			auto const subby = clone_expr(substitute);
			free(e->as.var.ptr);
			// maybe not?
			*e = *subby;
			free(subby);
		}
		break;
	}
	case ABS: {
		change_happened = beta_reduce_once(e->as.abs.body, var, substitute);
		break;
	}
	case APP: {
		auto const lhs_changed = beta_reduce_once(e->as.app.lhs, var, substitute);
		auto const rhs_changed = beta_reduce_once(e->as.app.rhs, var, substitute);
		change_happened = lhs_changed || rhs_changed;
		break;
	};
	default: UNREACHABLE();
	}
	return change_happened;
}

struct pair {
	bool has_changed;
	Expr * e;
};

struct pair eval(Expr * e) {
	auto change_happened = false;
	switch (e->type) {
	case VAR: break;
	case ABS: {
		auto const ret = eval(e->as.abs.body);
		e->as.abs.body = ret.e;
		change_happened = ret.has_changed;
		break;
	}
	case APP: {
		auto const lhs = e->as.app.lhs;
		auto const rhs = e->as.app.rhs;
		if (lhs->type == ABS) {
			beta_reduce_once(lhs->as.abs.body, lhs->as.abs.param, rhs);
			free(e);
			e = lhs->as.abs.body;
			free(lhs->as.abs.param.ptr);
			free(lhs);
			free_expr(rhs);
			change_happened = true;
		} else {
			auto const ret_lhs = eval(lhs);
			auto const ret_rhs = eval(rhs);
			e->as.app.lhs = ret_lhs.e;
			e->as.app.rhs = ret_rhs.e;
			change_happened = ret_lhs.has_changed || ret_rhs.has_changed;
		}
		break;
	};
	default: UNREACHABLE();
	}
	return (struct pair) {
		.has_changed = change_happened,
		.e = e,
	};
}

int main(int argc, char * argv[]) {
	if (argc < 2) {
		fprintf(stderr, "Usage: %s <file>\n", argv[0]);
		return EXIT_FAILURE;
	}
	auto const fd = open(argv[1], O_RDONLY);
	if (fd == ERROR) {
		perror("open");
		return EXIT_FAILURE;
	}
	struct stat file_info = {};
	if (fstat(fd, &file_info) == ERROR) {
		perror("fstat");
		close(fd);
		return EXIT_FAILURE;
	}
	char * const file_contents = malloc(file_info.st_size + 1);
	file_contents[file_info.st_size] = '\0';
	auto const bytes_read = read(fd, file_contents, file_info.st_size);
	assert (bytes_read == file_info.st_size);
	printf("Successfully read %ld bytes\n", bytes_read);
	close(fd);
	auto ts = lexer(file_contents, bytes_read);
	free(file_contents);
	auto e = ast(ts.len, ts.ptr);
	free_tokens(ts);
	shadow(e);

	size_t max_cycles = 100;
	for (size_t cycles = 0;; ++cycles) {
		//print_expr(e);
		//printf("\n");
		auto const ret = eval(e);
		e = ret.e;
		if (cycles > 0 && !ret.has_changed) {
			print_expr(e);
			printf("\n");
			break;
		};
		//printf("%.2zu: ", cycles);
		if (cycles >= max_cycles) {
			printf("...\n");
			break;
		}
		//print_expr(e);
		//printf("\n");
		//printf("%.2zu: ", cycles);
		shadow(e);
	}
	free_expr(e);
}
