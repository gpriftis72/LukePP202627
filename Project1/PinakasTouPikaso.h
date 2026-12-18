#ifndef PINKASTOUPIKASO
#define PINKASTOUPIKASO

#include <stddef.h>

typedef struct {
    void  *data;       /* contiguous storage                   */
    size_t elem_size;  /* size of one element in bytes         */
    size_t size;       /* number of stored elements            */
    size_t cap;        /* allocated capacity (in elements)     */
} Vector;

void   vec_init(Vector *v, size_t elem_size);
void   vec_free(Vector *v);
int    vec_reserve(Vector *v, size_t cap);
int    vec_push(Vector *v, const void *elem);
int    vec_insert(Vector *v, size_t idx, const void *elem);
void   vec_remove(Vector *v, size_t idx);
void  *vec_at(const Vector *v, size_t idx);

#endif
