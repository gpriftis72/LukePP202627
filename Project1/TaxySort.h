#ifndef TAXY_SORT_H
#define TAXY_SORT_H

#include <stddef.h>

typedef int (*cmp_fn)(const void *a, const void *b);

void   quick_sort(void *base, size_t n, size_t sz, cmp_fn cmp);
void   insertion_sort(void *base, size_t n, size_t sz, cmp_fn cmp);
int    is_sorted(const void *base, size_t n, size_t sz, cmp_fn cmp);

size_t lower_bound(const void *base, size_t n, size_t sz, const void *key, cmp_fn cmp);

#endif
