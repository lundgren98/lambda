#include <assert.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "util.h"

void free_vec(vec * v, void (* callback)(void *)) {
	for (size_t i = 0; i < v->len; ++i) {
		auto const foo = (void *)&((char *) v->ptr)[i * v->size_of_elem];
		callback(foo);
	}
}

void push(vec * v, void const * elem) {
	assert(v->cap != 0);
	if (v->len + 1 > v->cap) {
		v->cap *= 2;
		v->ptr = realloc(v->ptr, v->cap * v->size_of_elem);
	}
	memmove(&((char *) v->ptr)[v->len * v->size_of_elem], elem, v->size_of_elem);
	++v->len;
}

void * get(vec const * const v, size_t i) {
	assert(v->len > i);
	return &((char *) v->ptr)[i * v->size_of_elem];
}

void * last(vec * v) {
	return get(v, v->len - 1);
}

void * pop(vec * v) {
	auto const ret = last(v);
	--v->len;
	return ret;
}

[[nodiscard("allocation")]]
str copy_str(str const * s) {
	auto const ret = (str) { .len = s->len, .ptr = malloc(s->len + 1) };
	memcpy(ret.ptr, s->ptr, s->len + 1);
	return ret;
}

[[nodiscard("allocation")]]
str concat_str(str const * s0, str const * s1) {
	auto const ret = (str) { .len = s0->len + s1->len, .ptr = malloc(s0->len + s1->len + 1) };
	memcpy(ret.ptr, s0->ptr, s0->len);
	memcpy(&ret.ptr[s0->len], s1->ptr, s1->len + 1);
	return ret;
}

[[nodiscard("allocation")]]
str to_str(char const * const s, size_t len) {
	auto const ret = (str) { .len = len, .ptr = calloc(len + 1, sizeof(char)) };
	memcpy(ret.ptr, s, len);
	return ret;
}

bool is_eq_str(str s0, str s1) {
	return s0.len == s1.len && !strcmp(s0.ptr, s1.ptr);
}
