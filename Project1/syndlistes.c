#include <stdlib.h>
#include <string.h>
#include "syndlistes.h"

void list_init(List *l, size_t elem_size)
{
    l->head = l->tail = NULL;
    l->size = 0;
    l->elem_size = elem_size;
}

void list_free(List *l)
{
    ListNode *n = l->head;
    while (n) {
        ListNode *next = n->next;
        free(n->data);
        free(n);
        n = next;
    }
    l->head = l->tail = NULL;
    l->size = 0;
}

int list_push_back(List *l, const void *elem)
{
    ListNode *n = malloc(sizeof *n);
    if (!n)
        return -1;
    n->data = malloc(l->elem_size);
    if (!n->data) {
        free(n);
        return -1;
    }
    memcpy(n->data, elem, l->elem_size);
    n->next = NULL;
    if (l->tail)
        l->tail->next = n;
    else
        l->head = n;
    l->tail = n;
    l->size++;
    return 0;
}

size_t list_remove_if(List *l, list_pred pred, const void *ctx)
{
    size_t removed = 0;
    ListNode *prev = NULL, *cur = l->head;

    while (cur) {
        ListNode *next = cur->next;
        if (pred(cur->data, ctx)) {
            if (prev)
                prev->next = next;
            else
                l->head = next;
            if (l->tail == cur)
                l->tail = prev;
            free(cur->data);
            free(cur);
            l->size--;
            removed++;
        } else {
            prev = cur;
        }
        cur = next;
    }
    return removed;
}
