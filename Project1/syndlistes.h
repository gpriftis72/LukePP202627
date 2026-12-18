#ifndef SYNDLISTES_H
#define SYNDLISTES_H

#include <stddef.h>

typedef struct ListNode {
    void            *data;
    struct ListNode *next;
} ListNode;

typedef struct {
    ListNode *head;
    ListNode *tail;
    size_t    size;
    size_t    elem_size;
} List;

typedef int (*list_pred)(const void *elem, const void *ctx);

void   list_init(List *l, size_t elem_size);
void   list_free(List *l);
int    list_push_back(List *l, const void *elem);
size_t list_remove_if(List *l, list_pred pred, const void *ctx);

#endif
