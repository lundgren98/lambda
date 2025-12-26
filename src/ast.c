#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "lex.h"
#include "util.h"

#define DEBUG false
#define RETURN_PRINT(val, x) do { if (DEBUG) printf("%s\n", x); return val; } while(0)

bool try_represent_as_pair(Expr const * e) {
	if (e->type != ABS) RETURN_PRINT(false, "p not abs!");
	auto const pair_param = e->as.abs.param;
	auto pair_body = e->as.abs.body;
	if (pair_body->type != APP) RETURN_PRINT(false, "p-body not app");
	auto const pair = pair_body->as.app.lhs;
	if (pair->type != APP) RETURN_PRINT(false, "p-body lhs not app");
	auto const pair_identifier = pair->as.app.lhs;
	if (pair_identifier->type != VAR) RETURN_PRINT(false, "p-body func not var");
	if (!is_eq_str(pair_identifier->as.var, pair_param)) RETURN_PRINT(false, "p-body func not p");
	auto const head = pair->as.app.rhs;
	auto const tail = pair_body->as.app.rhs;
	printf("[");
	print_expr(head);
	printf(", ");
	print_expr(tail);
	printf("]");
	return true;
}

bool try_represent_as_number(Expr const * e) {
	if (e->type != ABS) RETURN_PRINT(false, "f not abs!");
	auto const f = e->as.abs.param;
	auto x_body = e->as.abs.body;
	if (x_body->type != ABS) RETURN_PRINT(false, "x for abs");
	auto const x = x_body->as.abs.param;
	Expr * body = x_body->as.abs.body;
	uint64_t count = 0;
	while (body->type == APP) {
		if (body->as.app.lhs->type != VAR) RETURN_PRINT(false, "lhs not var");
		if (!is_eq_str(f, body->as.app.lhs->as.var)) RETURN_PRINT(false, "lhs not f");
		++count;
		body = body->as.app.rhs;
	}
	if (body->type != VAR) RETURN_PRINT(false, "rhs not var");
	if (!is_eq_str(x, body->as.var)) RETURN_PRINT(false, "rhs not x");
	printf("%lu", count);
	return true;
}

void print_expr(Expr const * e) {
	assert(e != nullptr);
	if (try_represent_as_number(e)) return;
	if (try_represent_as_pair(e)) return;
	switch (e->type) {
		case VAR: {
			printf("%s", e->as.var.ptr);
			break;
		}
		case ABS: {
			printf("\\");
			printf("%s.", e->as.abs.param.ptr);
			print_expr(e->as.abs.body);
			break;
		}
		case APP: {
			if (e->as.app.lhs->type == ABS) printf("(");
			print_expr(e->as.app.lhs);
			if (e->as.app.lhs->type == ABS) printf(")");
			printf(" ");
			if (e->as.app.rhs->type != VAR) printf("(");
			print_expr(e->as.app.rhs);
			if (e->as.app.rhs->type != VAR) printf(")");
			break;
		}
		default: UNREACHABLE();

	}
}

[[nodiscard("allocation")]]
Expr * clone_expr(Expr * e) {
	Expr * new = calloc(1, sizeof(Expr));
	new->type = e->type;
	new->source_location = e->source_location;
	switch (e->type) {
	case VAR: {
		new->as.var = copy_str(&e->as.var);
		break;
	}
	case ABS: {
		new->as.abs.param = copy_str(&e->as.abs.param);
		new->as.abs.body = clone_expr(e->as.abs.body);
		break;
	}
	case APP: {
		new->as.app.lhs = clone_expr(e->as.app.lhs);
		new->as.app.rhs = clone_expr(e->as.app.rhs);
		break;
	};
	default: UNREACHABLE();
	}
	return new;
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
	free(e);
}

[[nodiscard("allocation")]]
static
Expr * _ast(size_t const size, Token const tokens[size], size_t * const ii, bool right_assosiative) {
	size_t i = *ii;
	assert(size > i);
	auto const tok = tokens[i];
	Expr * expr = nullptr;
	switch (tok.type) {
	case BACKSLASH: {
		vec params = {
			.size_of_elem = sizeof(str),
			.cap = 1,
			.ptr = malloc(sizeof(str))
		};
		assert(size > i + 3);
		++i;
		for (; tokens[i+1].type == SPACE; i += 2) {
			assert(size > i + 2);
			auto const name_token = tokens[i];
			assert(name_token.type == NAME);
			auto const dot_or_space_token = tokens[i+1];
			assert(tokens[i+1].type == DOT || tokens[i+1].type == SPACE);
			auto const param = copy_str(&tokens[i].name);
			push(&params, &param);
		}
		assert(tokens[i+1].type == DOT);
		auto const param = copy_str(&tokens[i].name);
		push(&params, &param);

		i += 2;
		while (tokens[i].type == SPACE) ++i;
		auto body = _ast(size, tokens, &i, true);
		while (params.len > 0) {
			auto const param = *(str *) pop(&params);
			expr = calloc(1, sizeof(Expr));
			*expr = (Expr) {
				.source_location = tokens[*ii].source_location,
				.type = ABS,
				.as.abs = (Abstraction) { .param = param, .body = body },
			};
			body = expr;
		}
		free(params.ptr);
		break;
	}
	case NAME: {
		expr = calloc(1, sizeof(Expr));
		*expr = (Expr) {
			.source_location = tokens[*ii].source_location,
			.type = VAR,
			.as.var = copy_str(&tok.name),
		};
		++i;
		break;
	}
	case LPAREN: {
		assert(size > i + 2);
		++i;
		while (tokens[i].type == SPACE) ++i;
		expr = _ast(size, tokens, &i, true);
		while (tokens[i].type == SPACE) ++i;
		assert(tokens[i].type == RPAREN);
		++i;
		break;
	}
	case SPACE:
	case DOT:
	default: {
			 printf("%d\n", tok.type);
			 UNREACHABLE();
		 }; // WILL LEAK
	}
	assert(*ii != i);
	while (right_assosiative && i+1 < size && tokens[i].type == SPACE && tokens[i+1].type != RPAREN) {
		++i;
		auto const lhs = expr;
		auto const rhs = _ast(size, tokens, &i, false);
		expr = calloc(1, sizeof(Expr));
		*expr = (Expr) {
			.source_location = expr->source_location,
			.type = APP,
			.as.app = (Application) { .lhs = lhs, .rhs = rhs },
		};
	}
	*ii = i;
	return expr;
}

[[nodiscard("allocation")]]
Expr * ast(size_t const size, Token const tokens[size]) {
	size_t i = 0;
	return _ast(size, tokens, &i, true);
}

/* \x.\x.x
 *       ^ expr.type == VAR
 *     ^ expr.type == ABS expr.as.abs.param
 *       ^ if vars.has_key(x) vars.push(x)
 *     ^ vars.has_key(x)
 *
 *
 * (\x1.(\x0.x0 \y.y))
 * abs {
 * 	param = x0
 * 	body = abs {
 * 	          param = x1
 * 	          body = Var {
 * 	          	name = x1
 * 	          }
 * 	       }
 * }
 * 
 *
 *
 * x -> if has_key push
 * \x.e -> shadows(e); has_key(x)
 * (e0 e1) -> shadows(e0) shadows(e1)
 *
 *
 *  0   1  
 * \x0.(\x1.x1) x0
 * ^ if (NOT vars.has_key(x)) vars[x] = 0;
 *     ^ if vars.has_key(x) vars[x] += 1;
 * */
struct key_val_pair {
	str key;
	size_t val;
};

void free_hm_elem(void * elem) {
	str * s = elem;
	free(s->ptr);
}

void free_hashmap(vec hm) {
	free_vec(&hm, free_hm_elem);
	free(hm.ptr);
}

bool has_key(vec * hashmap, str key) {
	auto retval = false;
	for (size_t i = 0; i < hashmap->len; ++i) {
		auto const kvp = (struct key_val_pair *) get(hashmap, i);
		if (is_eq_str(key, kvp->key)) {
			retval = true;
			break;
		}
	}
	return retval;
}

/* WARNING: DOES NOT CHECK IF ITEM EXISTS. USE has_key BEFORE THIS */
size_t get_val(vec * hashmap, str key) {
	size_t retval = 0;
	for (size_t i = 0; i < hashmap->len; ++i) {
		auto const kvp = (struct key_val_pair *) get(hashmap, i);
		if (is_eq_str(key, kvp->key)) {
			retval = kvp->val;
			break;
		}
	}
	return retval;
}

/* WARNING: DOES NOT CHECK IF ITEM EXISTS. USE has_key BEFORE THIS */
void update(vec * hashmap, str key, size_t val) {
	bool updated = false;
	for (size_t i = 0; i < hashmap->len; ++i) {
		auto const kvp = (struct key_val_pair *) get(hashmap, i);
		if (is_eq_str(key, kvp->key)) {
			kvp->val = val;
			updated = true;
			break;
		}
	}
}

void insert_kv_pair(vec * hashmap, str key, size_t val) {
	auto const kvp = (struct key_val_pair) {
		.key = key,
		.val = val,
	};
	push(hashmap, &kvp);
}

str create_new_var_name(str s, size_t i) {
	auto const numoflet = 'z' - 'a';
	char buffer[5] = {};
	buffer[0] =  (i % numoflet) + 'a' - 1;
	buffer[1] = ((i / (1 * numoflet)) % numoflet);
	buffer[2] = ((i / (2 * numoflet)) % numoflet);
	buffer[3] = ((i / (3 * numoflet)) % numoflet);
	for (size_t j = 1; j < 4; ++j) {
		buffer[j] += buffer[j] ? 'a' - 1 : 0;
	}
	auto const len = strlen(buffer);
	auto const new_name = to_str(buffer, len);
	free(s.ptr);
	return new_name;
}

void _shadow(Expr * e, vec * vars, size_t * count) {
	if (e->type == VAR) {
		if (has_key(vars, e->as.var) == true) {
			auto const id = get_val(vars, e->as.var);
			auto const new_var = create_new_var_name(e->as.var, id);
			e->as.var = new_var;
		} else {
			++*count;
			auto const new_var = create_new_var_name(e->as.var, *count);
			e->as.var = new_var;
		}
	}
	if (e->type == ABS) {
		auto const param = copy_str(&e->as.abs.param);
		auto const body = e->as.abs.body;
		++*count;
		size_t id = 0;
		if (has_key(vars, param)) {
			id = get_val(vars, param);
			update(vars, param, *count);
		// reoccuring parameter has already been stored in vars
		// so free the underlying
			free(param.ptr);
		} else {
			insert_kv_pair(vars, param, *count);
			id = get_val(vars, param);
		}
		auto const new_param = create_new_var_name(e->as.abs.param, *count);
		e->as.abs.param = new_param;
		_shadow(body, vars, count);
	}
	if (e->type == APP) {
		_shadow(e->as.app.rhs, vars, count);
		_shadow(e->as.app.lhs, vars, count);
	}
}

void shadow(Expr * e) {
	vec vars = {
		.size_of_elem = sizeof(struct key_val_pair),
		.cap = 16
	};
	vars.ptr = calloc(vars.cap, vars.size_of_elem);
	size_t count = 0;
	_shadow(e, &vars, &count);
	free_hashmap(vars);
}
