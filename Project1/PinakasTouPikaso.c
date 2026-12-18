/* vector.c - Generic dynamic array implementation. */
#include <stdlib.h>
#include <string.h>
#include "PinakasTouPikaso.h"

void vec_init(Vector *v, size_t elem_size)
{
    v->data = NULL;
    v->elem_size = elem_size;
    v->size = 0;
    v->cap = 0;
}

void vec_free(Vector *v)
{
    free(v->data);
    v->data = NULL;
    v->size = v->cap = 0;
}

int vec_reserve(Vector *v, size_t cap)
{
    if (cap <= v->cap)
        return 0;
    void *p = realloc(v->data, cap * v->elem_size);
    if (!p)
        return -1;
    v->data = p;
    v->cap = cap;
    return 0;
}

static int grow_if_full(Vector *v)
{
    if (v->size < v->cap)
        return 0;
    return vec_reserve(v, v->cap ? v->cap * 2 : 8);
}

void *vec_at(const Vector *v, size_t idx)
{
    return (char *)v->data + idx * v->elem_size;
}

int vec_push(Vector *v, const void *elem)
{
    if (grow_if_full(v) < 0)
        return -1;
    memcpy(vec_at(v, v->size), elem, v->elem_size);
    v->size++;
    return 0;
}

int vec_insert(Vector *v, size_t idx, const void *elem)
{
    if (idx > v->size)
        return -1;
    if (grow_if_full(v) < 0)
        return -1;
    memmove(vec_at(v, idx + 1), vec_at(v, idx), (v->size - idx) * v->elem_size);
    memcpy(vec_at(v, idx), elem, v->elem_size);
    v->size++;
    return 0;
}

void vec_remove(Vector *v, size_t idx)
{
    if (idx >= v->size)
        return;
    memmove(vec_at(v, idx), vec_at(v, idx + 1), (v->size - idx - 1) * v->elem_size);
    v->size--;
}