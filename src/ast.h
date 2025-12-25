#ifndef AST_H
#define AST_H
#include "util.h"
#include "lex.h"

typedef enum {
	VAR,
	ABS,
	APP,
} Expr_type;

typedef struct Expr Expr;
typedef struct { str param; Expr * body; } Abstraction;
typedef struct { Expr * lhs; Expr * rhs; } Application;

struct Expr {
	size_t source_location;
	Expr_type type;
	union {
		str var;
		Abstraction abs;
		Application app;
	} as;
};

void print_expr(Expr const * e);
void free_expr(Expr * e);
[[nodiscard("allocation")]]
Expr * clone_expr(Expr * e);
[[nodiscard("allocation")]]
Expr * ast(size_t const size, Token const tokens[size]);
void shadow(Expr * e);

#endif
