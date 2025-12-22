#ifndef UTIL_H
#define UTIL_H

#include <stdio.h>
#include <stdlib.h>
#define TODO(x) do { printf("todo: %s", x); exit(EXIT_FAILURE); } while(0)
#define UNREACHABLE() do { printf("unreachable: %s at %s:%d\n", __func__, __FILE__, __LINE__); exit(EXIT_FAILURE); } while(0)

/* A dynamic array. WARNING: loses all type information!
 */
typedef struct {
	size_t size_of_elem; /* in bytes */
	size_t len;
	size_t cap;
	void * ptr;
} vec;

void free_vec(vec * v, void (* callback)(void *));

void push(vec * v, void const * elem);

void * get(vec const * const v, size_t i);

void * last(vec * v);

void * pop(vec * v);

// STR
typedef struct {
	size_t len;
	char * ptr;
} str;

[[nodiscard("allocation")]]
str copy_str(str const * s);

[[nodiscard("allocation")]]
str concat_str(str const * s0, str const * s1);

[[nodiscard("allocation")]]
str to_str(char const * const s, size_t len);

bool is_eq_str(str s0, str s1);
#endif
