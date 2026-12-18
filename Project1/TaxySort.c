#include <stdlib.h>
#include <string.h>
#include "TaxySort.h"

#define AT(b, i, sz) ((unsigned char *)(b) + (size_t)(i) * (sz))

static void swap_bytes(unsigned char *a, unsigned char *b, size_t sz)
{
    if (a == b)
        return;
    while (sz--) {
        unsigned char t = *a;
        *a++ = *b;
        *b++ = t;
    }
}

void insertion_sort(void *base, size_t n, size_t sz, cmp_fn cmp)
{
    if (n < 2)
        return;
    unsigned char *tmp = malloc(sz);
    if (!tmp)
        return;
    for (size_t i = 1; i < n; i++) {
        memcpy(tmp, AT(base, i, sz), sz);
        size_t j = i;
        while (j > 0 && cmp(AT(base, j - 1, sz), tmp) > 0) {
            memcpy(AT(base, j, sz), AT(base, j - 1, sz), sz);
            j--;
        }
        memcpy(AT(base, j, sz), tmp, sz);
    }
    free(tmp);
}

static void qs(unsigned char *b, long lo, long hi, size_t sz, cmp_fn cmp)
{
    while (lo < hi) {
        if (hi - lo < 16) {
            insertion_sort(AT(b, lo, sz), (size_t)(hi - lo + 1), sz, cmp);
            return;
        }
        long mid = lo + (hi - lo) / 2;
        swap_bytes(AT(b, mid, sz), AT(b, hi, sz), sz);
        long i = lo;
        for (long j = lo; j < hi; j++)
            if (cmp(AT(b, j, sz), AT(b, hi, sz)) < 0)
                swap_bytes(AT(b, i++, sz), AT(b, j, sz), sz);
        swap_bytes(AT(b, i, sz), AT(b, hi, sz), sz);

        if (i - lo < hi - i) {
            qs(b, lo, i - 1, sz, cmp);
            lo = i + 1;
        } else {
            qs(b, i + 1, hi, sz, cmp);
            hi = i - 1;
        }
    }
}

void quick_sort(void *base, size_t n, size_t sz, cmp_fn cmp)
{
    if (n > 1)
        qs(base, 0, (long)n - 1, sz, cmp);
}

int is_sorted(const void *base, size_t n, size_t sz, cmp_fn cmp)
{
    for (size_t i = 1; i < n; i++)
        if (cmp(AT(base, i - 1, sz), AT(base, i, sz)) > 0)
            return 0;
    return 1;
}

size_t lower_bound(const void *base, size_t n, size_t sz,
                   const void *key, cmp_fn cmp)
{
    size_t lo = 0, hi = n;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (cmp(AT(base, mid, sz), key) < 0)
            lo = mid + 1;
        else
            hi = mid;
    }
    return lo;
}